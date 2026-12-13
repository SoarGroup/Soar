#include "portability.h"

/////////////////////////////////////////////////////////////////
// KernelSML class file.
//
// Author: Douglas Pearson, www.threepenny.net
// Date  : August 2004
//
// This class represents the translation point between SML and gSKI.
//
// It will maintain the information needed to communicate with gSKI
// and send and receive messages to the client (a tool or simulation).
//
/////////////////////////////////////////////////////////////////

#include "sml_KernelSML.h"

#include "sml_Utils.h"
#include "sml_AgentSML.h"
#include "sml_Connection.h"
#include "sml_OutputListener.h"
#include "sml_ConnectionManager.h"
#include "sml_Events.h"
#include "sml_RunScheduler.h"
#include "sml_EmbeddedConnection.h"

#include "thread_Lock.h"
#include "thread_Thread.h"
#include "symbol.h"
#include "working_memory.h"

#include <atomic>
#include <iostream>
#include <fstream>
#include <map>
#include <stdlib.h>

using namespace sml ;

// On Windows this is set to the DLL's hModule handle.
void* KernelSML::s_hModule = NULL ;

static std::atomic<int> s_ActiveKernelCount(0) ;

static soar_thread::Mutex* GetGlobalKernelMutex()
{
    static soar_thread::Mutex* s_pGlobalKernelMutex = new soar_thread::Mutex() ;
    return s_pGlobalKernelMutex ;
}

static thread_local int s_GlobalKernelLockDepth = 0 ;

KernelExecutionLock::KernelExecutionLock(KernelSML* pKernel)
    : m_pKernel(pKernel), m_pKernelMutex(pKernel ? pKernel->GetKernelMutex() : NULL)
{
    if (m_pKernelMutex)
    {
        m_pKernelMutex->Lock() ;
        if (m_pKernel->m_OwnerLockDepth++ == 0)
        {
            m_pKernel->m_OwnerThread.store(std::this_thread::get_id(), std::memory_order_release) ;
        }
    }
    GetGlobalKernelMutex()->Lock() ;
    ++s_GlobalKernelLockDepth ;
}

KernelExecutionLock::~KernelExecutionLock()
{
    assert(s_GlobalKernelLockDepth > 0) ;
    --s_GlobalKernelLockDepth ;
    GetGlobalKernelMutex()->Unlock() ;
    if (m_pKernelMutex)
    {
        assert(m_pKernel && m_pKernel->m_OwnerLockDepth > 0) ;
        if (--m_pKernel->m_OwnerLockDepth == 0)
        {
            m_pKernel->m_OwnerThread.store(std::thread::id(), std::memory_order_release) ;
        }
        m_pKernelMutex->Unlock() ;
    }
}

KernelCallbackUnlockScope::KernelCallbackUnlockScope(Connection* pConnection)
    : m_SavedDepth(0)
{
    /* Keep both m_pKernelMutex and s_pGlobalKernelMutex continuously locked in all
     * single-kernel processes and on all synchronous in-thread connections. Release
     * ONLY the process-wide singleton mutex when multiple KernelSML instances are
     * active in the same process AND this callback blocks across an async/remote IPC
     * boundary, keeping this KernelSML's own m_pKernelMutex locked (K_i -> Global). */
    if (pConnection
        && (pConnection->IsAsynchronous() || pConnection->IsRemoteConnection())
        && s_ActiveKernelCount.load(std::memory_order_acquire) > 1
        && s_GlobalKernelLockDepth > 0)
    {
        m_SavedDepth = s_GlobalKernelLockDepth ;
        s_GlobalKernelLockDepth = 0 ;
        soar_thread::Mutex* pGlobalMutex = GetGlobalKernelMutex() ;
        for (int i = 0; i < m_SavedDepth; ++i)
        {
            pGlobalMutex->Unlock() ;
        }
    }
}

KernelCallbackUnlockScope::~KernelCallbackUnlockScope()
{
    if (m_SavedDepth > 0)
    {
        soar_thread::Mutex* pGlobalMutex = GetGlobalKernelMutex() ;
        for (int i = 0; i < m_SavedDepth; ++i)
        {
            pGlobalMutex->Lock() ;
        }
        assert(s_GlobalKernelLockDepth == 0) ;
        s_GlobalKernelLockDepth = m_SavedDepth ;
    }
}

static soarxml::ElementXML* AddErrorMsg(Connection* pConnection, soarxml::ElementXML* pResponse, char const* pErrorMsg, int errorCode = -1)
{
    pConnection->AddErrorToSMLResponse(pResponse, pErrorMsg, errorCode) ;
    return pResponse ;
}

/*************************************************************
* @brief    Creates the singleton kernel object.
*************************************************************/
KernelSML* KernelSML::CreateKernelSML(int portToListenOn)
{
    return new KernelSML(portToListenOn);
}

KernelSML::KernelSML(int portToListenOn)
{
    s_ActiveKernelCount.fetch_add(1, std::memory_order_acq_rel) ;

    // We'll use this to make sure only one connection is executing commands
    // in this kernel at a time; KernelExecutionLock pairs it with the
    // process-wide Soar kernel mutex.
    m_pKernelMutex = new soar_thread::Mutex() ;
    m_pAgentMapMutex = new soar_thread::Mutex() ;
    m_OwnerThread.store(std::thread::id(), std::memory_order_relaxed) ;
    m_OwnerLockDepth = 0 ;
    m_pConnectionManager = NULL ;

    {
        KernelExecutionLock lock(this) ;

        // Initalize the event map
        m_pEventMap = new Events() ;

        // Give the command line interface a reference to the kernel interface
        m_CommandLineInterface.SetKernel(this);

        // Create the map from command name to handler function
        BuildCommandMap() ;

        // Start the kernel listener listening for events from gSKI
        m_AgentListener.Init(this);
        m_RhsListener.Init(this);
        m_SystemListener.Init(this);
        m_UpdateListener.Init(this) ;
        m_StringListener.Init(this) ;

        m_SuppressSystemStart = false ;
        m_SuppressSystemStop  = false ;
        m_RequireSystemStop.store(false, std::memory_order_relaxed) ;

        m_pRunScheduler = new RunScheduler(this) ;

        m_EchoCommands = false ;

        m_InterruptCheckRate = 10;
    }

    // Start listening for incoming connections only after all KernelSML members are initialized
    m_pConnectionManager = new ConnectionManager(portToListenOn, this) ;
}

int KernelSML::GetListenerPort()
{
    return m_pConnectionManager->GetListenerPort();
}

/** Deletes all agents and optionally waits until this has actually happened (if the agent is running there may be a delay) */
void KernelSML::DeleteAllAgents(bool waitTillDeleted)
{
    // We don't want to walk the map.iterator() while we're deleting elements.
    // Instead we just "pop" elements out of the map and delete them.
    while (m_AgentMap.size() != 0)
    {
        AgentSML* pAgentSML = m_AgentMap.begin()->second ;
        size_t agentCount = m_AgentMap.size() ;

        HandleDestroyAgent(pAgentSML, 0, 0, 0, 0);

        // Now wait for the agent to be deleted (if we were requested to do so)
        int maxTries = 100 ;    // Wait for a second then abort anyway
        while (waitTillDeleted && agentCount == m_AgentMap.size() && maxTries > 0)
        {
            sml::Sleep(0, 10) ;
            maxTries-- ;
        }
    }
}

KernelSML::~KernelSML()
{
    // Shutdown the connection manager FIRST (outside KernelExecutionLock) while all
    // data is still valid so ListenerThread and ReceiverThread can finish and join
    // without deadlocking on KernelExecutionLock.
    Shutdown() ;

    {
        KernelExecutionLock lock(this) ;

        // ListenerThread and ReceiverThread have already joined in Shutdown(),
        // so synchronous destruction cannot race or defer.
        DeleteAllAgents(false) ;

        m_SystemListener.Clear();
        m_AgentListener.Clear();
        m_RhsListener.Clear();
        m_UpdateListener.Clear() ;
        m_StringListener.Clear() ;

        delete m_pEventMap ;

        delete m_pRunScheduler;
    }

    delete m_pConnectionManager ;

    delete m_pAgentMapMutex ;
    delete m_pKernelMutex ;

    s_ActiveKernelCount.fetch_sub(1, std::memory_order_acq_rel) ;
}

/*************************************************************
* @brief    Shutdown any connections and sockets in preparation
*           for the kernel process exiting.
*************************************************************/
void KernelSML::Shutdown()
{
    m_pConnectionManager->Shutdown() ;
}

void KernelSML::SetStopPoint(bool forever, smlRunStepSize runStepSize, smlPhase m_StopBeforePhase)
{
    if ((sml_DECIDE == runStepSize) || forever)
    {
        m_StopPoint = m_StopBeforePhase ;
    }
    else
    {
        m_StopPoint = sml_INPUT_PHASE ;
    }
}

/*************************************************************
* @brief    Notify listeners that this event has occured.
*************************************************************/
std::string KernelSML::FireLoadLibraryEvent(char const* pLibraryCommand)
{

    const int kBufferLength = 10000;
    char response[kBufferLength] ;
    response[0] = 0 ;

    StringListenerCallbackData callbackData;

    callbackData.pData = pLibraryCommand;
    callbackData.maxLengthReturnStringBuffer = kBufferLength;
    callbackData.pReturnStringBuffer = response;

    m_StringListener.OnKernelEvent(smlEVENT_LOAD_LIBRARY, 0, &callbackData);

    // This next bit of code is completely redundant, the strcpy below is basically a no-op:

    //if ( response[0] == 0 )
    //{
    //  // return zero length string for success
    //  strcpy(response, "") ;
    //}

    return response ;

}

std::string KernelSML::FireCliExtensionMessageEvent(char const* pCliExtCommand)
{

    const int kBufferLength = 10000;
    char response[kBufferLength] ;
    response[0] = 0 ;

    StringListenerCallbackData callbackData;

    callbackData.pData = pCliExtCommand;
    callbackData.maxLengthReturnStringBuffer = kBufferLength;
    callbackData.pReturnStringBuffer = response;

    m_StringListener.OnKernelEvent(smlEVENT_TCL_LIBRARY_MESSAGE, 0, &callbackData);

    return response ;

}
//////////////////////////////////////

/*************************************************************
* @brief    Send this message out to any clients that are listening.
*           These messages are from one client to another--kernelSML is just
*           facilitating the message passing process without knowing/caring what is being passed.
*************************************************************/
std::string KernelSML::SendClientMessage(AgentSML* pAgentSML, char const* pMessageType, char const* pMessage)
{
    char response[10000] ;
    response[0] = 0 ;

    bool ok = m_RhsListener.HandleEvent(smlEVENT_CLIENT_MESSAGE, pAgentSML, false, pMessageType, pMessage, sizeof(response), response) ;
    if (!ok)
    {
        // There was listening to this message
        strcpy(response, "**NOBODY RESPONDED**") ;
    }

    return response ;
}

/*************************************************************
* @brief    Send this command line out to all clients that have
*           registered a filter.  The result is the processed
*           version of the command line.
*           Returns true if at least one filter was registered.
*************************************************************/
bool KernelSML::SendFilterMessage(AgentSML* pAgent, char const* pCommandLine, std::string* pResult)
{
    std::string s_response;

    bool ok = m_RhsListener.HandleFilterEvent(smlEVENT_FILTER, pAgent, pCommandLine, s_response);

    if (!ok)
    {
        // Nobody was listening, so just return the original command line
        *pResult = pCommandLine ;
        return false ;
    }
    else
    {
        // Somebody filtered this command, so return the results of that filtering
        // (this can be "")
        *pResult = s_response.c_str() ;
        return true ;
    }
}

/*************************************************************
* @brief    Returns true if at least one filter is registered.
*************************************************************/
bool KernelSML::HasFilterRegistered()
{
    ConnectionList* pListeners = m_RhsListener.GetRhsListeners(sml_Names::kFilterName) ;

    return (pListeners && pListeners->size() > 0) ;
}

/*************************************************************
* @brief Convert from a string version of an event to the int (enum) version.
*        Returns smlEVENT_INVALID_EVENT (== 0) if the string is not recognized.
*************************************************************/
int KernelSML::ConvertStringToEvent(char const* pStr)
{
    return m_pEventMap->ConvertToEvent(pStr) ;
}

/*************************************************************
* @brief Convert from int version of an event to the string form.
*        Returns NULL if the id is not recognized.
*************************************************************/
char const* KernelSML::ConvertEventToString(int id)
{
    return m_pEventMap->ConvertToString(id) ;
}

/*************************************************************
* @brief    Add a new connection to the list of connections
*           we're aware of to this soar kernel.
*************************************************************/
void KernelSML::AddConnection(Connection* pConnection)
{
    m_pConnectionManager->AddConnection(pConnection) ;

    if (!pConnection || !pConnection->IsRemoteConnection())
    {
        KernelExecutionLock lock(this) ;
        this->FireSystemEvent(smlEVENT_AFTER_CONNECTION) ;
    }
}

/*************************************************************
* @brief    Receive and process any messages from remote connections
*           that are waiting on a socket.
*           Returning false indicates we should stop checking
*           for more messages (and presumably shutdown completely).
*************************************************************/
bool KernelSML::ReceiveAllMessages()
{
    return m_pConnectionManager->ReceiveAllMessages() ;
}

/*************************************************************
* @brief    There should always be exactly one local connection
*           to us (the process that loaded us).
*************************************************************/
Connection* KernelSML::GetEmbeddedConnection()
{
    int index = 0 ;
    for (Connection* pConnection = m_pConnectionManager->GetConnectionByIndex(index) ; pConnection != NULL ; index++)
    {
        if (!pConnection->IsRemoteConnection())
        {
            return pConnection ;
        }
    }

    return NULL ;
}

/*************************************************************
* @brief    Stop the thread that is used to receive messages
*           from remote connections.  We do this when we're
*           using a "synchronized" embedded connection, which
*           means commands execute in the client's thread instead
*           of the receiver thread.
*************************************************************/
void KernelSML::StopReceiverThread()
{
    m_pConnectionManager->StopReceiverThread() ;
}

/*************************************************************
* @brief Turning this on means we'll start dumping output about messages
*        being sent and received.  Currently this only applies to remote connections.
*************************************************************/
void KernelSML::SetTraceCommunications(bool state)
{
    m_pConnectionManager->SetTraceCommunications(state) ;
}

bool KernelSML::IsTracingCommunications()
{
    return m_pConnectionManager->IsTracingCommunications() ;
}

/*************************************************************
* @brief    Returns the number of agents.
*************************************************************/
int KernelSML::GetNumberAgents()
{
    // FIXME: this function should return unsigned
    return static_cast<int>(m_AgentMap.size());
}

/*************************************************************
* @brief    Remove any event listeners for this connection.
*************************************************************/
void KernelSML::RemoveAllListeners(Connection* pConnection)
{
    // Remove any agent specific listeners
    for (AgentMapIter iter = m_AgentMap.begin() ; iter != m_AgentMap.end() ; iter++)
    {
        AgentSML* pAgentSML = iter->second ;

        pAgentSML->RemoveAllListeners(pConnection) ;
    }

    // Remove any kernel event listeners
    m_AgentListener.RemoveAllListeners(pConnection);
    m_RhsListener.RemoveAllListeners(pConnection);
    m_SystemListener.RemoveAllListeners(pConnection);
    m_UpdateListener.RemoveAllListeners(pConnection) ;
    m_StringListener.RemoveAllListeners(pConnection) ;
}

/*************************************************************
* @brief    Delete the agent sml object for this agent.
*************************************************************/
bool KernelSML::DeleteAgentSML(const char* agentName)
{
    // See if we already have an object in our map
    AgentMapIter iter = m_AgentMap.find(agentName) ;

    if (iter == m_AgentMap.end())
    {
        return false ;
    }

    KernelAgentMapIter kiter = m_KernelAgentMap.find(iter->second->GetSoarAgent()) ;
    if (kiter == m_KernelAgentMap.end())
    {
        // Why is the agent in the gSKI map but not in the kernel map?
        assert(false) ;
        return false ;
    }

    // Delete the agent sml information
    // This is instead left up to the caller to do
    //AgentSML* pResult = iter->second ;
    //delete pResult ;

    // Erase the entry from the map
    {
        soar_thread::Lock mapLock(m_pAgentMapMutex) ;
        m_AgentMap.erase(iter) ;
    }
    m_KernelAgentMap.erase(kiter) ;

    return true ;
}

/*************************************************************
* @brief    Return a string to the caller.
*
* @param pResult    This is the string to be returned.
* @returns  False if the string is NULL.
*************************************************************/
bool KernelSML::ReturnResult(Connection* pConnection, soarxml::ElementXML* pResponse, char const* pResult)
{
    if (!pResult)
    {
        return false ;
    }

    pConnection->AddSimpleResultToSMLResponse(pResponse, pResult) ;

    return true ;
}

/*************************************************************
* @brief    Return an integer result to the caller.
*************************************************************/
bool KernelSML::ReturnIntResult(Connection* pConnection, soarxml::ElementXML* pResponse, int64_t result)
{
    char buf[TO_C_STRING_BUFSIZE];
    pConnection->AddSimpleResultToSMLResponse(pResponse, to_c_string(result, buf)) ;

    return true ;
}

/*************************************************************
* @brief    Return a boolean result to the caller.
*************************************************************/
bool KernelSML::ReturnBoolResult(Connection* pConnection, soarxml::ElementXML* pResponse, bool result)
{
    char const* pResult = result ? sml_Names::kTrue : sml_Names::kFalse ;
    pConnection->AddSimpleResultToSMLResponse(pResponse, pResult) ;
    return true ;
}

/*************************************************************
* @brief    Return an invalid argument error to the caller.
*************************************************************/
bool KernelSML::InvalidArg(Connection* pConnection, soarxml::ElementXML* pResponse, char const* pCommandName, char const* pErrorDescription)
{
    std::stringstream msg;
    msg << "Invalid arguments for command : " << pCommandName << pErrorDescription ;

    AddErrorMsg(pConnection, pResponse, msg.str().c_str()) ;

    // Return true because we've already added the error message.
    return true ;
}

/*************************************************************
* @brief    Look up an agent from its name.
*************************************************************/
AgentSML* KernelSML::GetAgentSML(char const* pAgentName)
{
    if (!pAgentName)
    {
        return NULL ;
    }

    AgentMapIter iter = m_AgentMap.find(pAgentName) ;

    if (iter == m_AgentMap.end())
    {
        return NULL ;
    }
    else
    {
        // If in the map, return it.
        return iter->second ;
    }
}

/*************************************************************
* @brief    Defines which phase we stop before when running by decision.
*           E.g. Pass input phase to stop just after generating output and before receiving input.
*           This is a setting which modifies the future behavior of "run <n> --decisions" commands.
*************************************************************/
void KernelSML::SetStopBefore(smlPhase phase)
{
    m_pRunScheduler->SetStopBefore(phase) ;
    this->FireSystemEvent(smlEVENT_SYSTEM_PROPERTY_CHANGED) ;
}

smlPhase KernelSML::GetStopBefore()
{
    return m_pRunScheduler->GetStopBefore() ;
}

top_level_phase KernelSML::ConvertSMLToSoarPhase(smlPhase phase)
{
    // check a few
    assert(INPUT_PHASE == static_cast< top_level_phase >(sml_INPUT_PHASE));
    assert(PREFERENCE_PHASE == static_cast< top_level_phase >(sml_PREFERENCE_PHASE));

    // just cast
    return static_cast< top_level_phase >(phase);
}


/*************************************************************
* @brief    Request that all agents stop soon
*************************************************************/
void KernelSML::InterruptAllAgents(smlStopLocationFlags stopLoc)
{
    for (AgentMapIter iter = m_AgentMap.begin() ; iter != m_AgentMap.end() ; iter++)
    {
        AgentSML* pAgentSML = iter->second ;
        pAgentSML->Interrupt(stopLoc) ;
    }
}

void KernelSML::ClearAllInterrupts()
{
    for (AgentMapIter iter = m_AgentMap.begin() ; iter != m_AgentMap.end() ; iter++)
    {
        AgentSML* pAgentSML = iter->second ;
        pAgentSML->ClearInterrupts() ;
    }
}

/*************************************************************
* @brief    Take an incoming command and call the appropriate
*           handler to process it.
*************************************************************/
bool KernelSML::ProcessCommand(char const* pCommandName, Connection* pConnection, AnalyzeXML* pIncoming, soarxml::ElementXML* pResponse)
{
    // Look up the function that handles this command
    CommandFunction pFunction = m_CommandMap[pCommandName] ;

    if (!pFunction)
    {
        // There is no handler for this command
        std::stringstream msg;
        msg << "Command " << pCommandName << " is not recognized by the kernel" ;

        AddErrorMsg(pConnection, pResponse, msg.str().c_str()) ;
        return false ;
    }

    // Look up the agent name parameter (most commands have this)
    char const* pAgentName = pIncoming->GetArgString(sml_Names::kParamAgent) ;

    AgentSML* pAgentSML = NULL ;

    if (pAgentName)
    {
        pAgentSML = GetAgentSML(pAgentName) ;

        if (!pAgentSML)
        {
            // Failed to find this agent
            std::stringstream msg;
            msg << "Could not find an agent with name: " << pAgentName ;
            AddErrorMsg(pConnection, pResponse, msg.str().c_str()) ;
            return false ;
        }
    }

    // Call to the handler (this is a pointer to member call so it's a bit odd)
    bool result = (this->*pFunction)(pAgentSML, pCommandName, pConnection, pIncoming, pResponse) ;

    // If we return false, we report a generic error about the call.
    if (!result)
    {
        std::stringstream msg;
        msg << "The call " << pCommandName << " failed to execute correctly." ;
        AddErrorMsg(pConnection, pResponse, msg.str().c_str()) ;
        return false ;
    }

    return true ;
}

/*************************************************************
* @brief    Takes an incoming SML message and responds with
*           an appropriate response message.
*
* @param pConnection    The connection this message came in on.
* @param pIncoming      The incoming message
*************************************************************/
soarxml::ElementXML* KernelSML::ProcessIncomingSML(Connection* pConnection, soarxml::ElementXML* pIncomingMsg)
{
    if (!pIncomingMsg || !pConnection)
    {
        return NULL ;
    }

    // Serialize execution across both this KernelSML and the process-wide Soar
    // kernel singletons (Memory_Manager, Output_Manager, Soar_Instance, gSoarRand).
    KernelExecutionLock lock(this) ;

    // For debugging, it's helpful to be able to look at the incoming message as an XML string.  Enable in kernel.h
    #ifdef DEBUG_INCOMING_SML
        char* pIncomingXML = pIncomingMsg->GenerateXMLString(true) ;
        fprintf(stderr, "Processing incoming message %s", pIncomingXML);
    #endif

    soarxml::ElementXML* pResponse = pConnection->CreateSMLResponse(pIncomingMsg) ;

    // Fatal error creating the response
    if (!pResponse)
    {
        return NULL ;
    }

    // Analyze the message and find important tags
    AnalyzeXML msg ;
    msg.Analyze(pIncomingMsg) ;

    // Get the "name" attribute from the <command> tag
    char const* pCommandName = msg.GetCommandName() ;

    if (pCommandName)
    {
        ProcessCommand(pCommandName, pConnection, &msg, pResponse) ;
    }
    else
    {
        // The message wasn't something we recognize.
        if (!msg.GetCommandTag())
        {
            AddErrorMsg(pConnection, pResponse, "Incoming message did not contain a <command> tag") ;
        }
        else
        {
            AddErrorMsg(pConnection, pResponse, "Incoming message did not contain a name attribute in the <command> tag") ;
        }
    }

#ifdef DEBUG
    // For debugging, it's helpful to be able to look at the response as XML
    char* pResponseXML = pResponse->GenerateXMLString(true) ;

    // Set a break point on this next line if you wish to see the incoming
    // and outgoing as XML before they get deleted.
    soarxml::ElementXML::DeleteString(pIncomingXML) ;
    soarxml::ElementXML::DeleteString(pResponseXML) ;
#endif

    return pResponse ;
}

void KernelSML::Symbol2String(Symbol* pSymbol,  bool refCounts, std::ostringstream& buffer)
{
    if (pSymbol->symbol_type == IDENTIFIER_SYMBOL_TYPE)
    {
        buffer << pSymbol->id->name_letter ;
        buffer << pSymbol->id->name_number ;
    }
    else if (pSymbol->symbol_type == VARIABLE_SYMBOL_TYPE)
    {
        buffer << pSymbol->var->name ;
    }
    else if (pSymbol->symbol_type == STR_CONSTANT_SYMBOL_TYPE)
    {
        buffer << pSymbol->sc->name ;
    }
    else if (pSymbol->symbol_type == INT_CONSTANT_SYMBOL_TYPE)
    {
        buffer << pSymbol->ic->value ;
    }
    else if (pSymbol->symbol_type == FLOAT_CONSTANT_SYMBOL_TYPE)
    {
        buffer << pSymbol->fc->value ;
    }

    if (refCounts)
    {
        buffer << "[" << pSymbol->reference_count << "]" ;
    }
}

std::string KernelSML::Wme2String(wme* pWME, bool refCounts)
{
    std::ostringstream buffer ;

    buffer << pWME->timetag << ":" ;

    Symbol2String(pWME->id, refCounts, buffer) ;
    buffer << " ^" ;
    Symbol2String(pWME->attr, refCounts, buffer) ;
    buffer << " " ;
    Symbol2String(pWME->value, refCounts, buffer) ;

    return buffer.str() ;
}

void KernelSML::PrintDebugWme(char const* pMsg, wme* pWME, bool refCounts)
{
    std::string str = Wme2String(pWME, refCounts) ;
    PrintDebugFormat("%s %s", pMsg, str.c_str()) ;
}

void KernelSML::PrintDebugSymbol(Symbol* pSymbol, bool refCounts)
{
    std::ostringstream buffer ;
    Symbol2String(pSymbol, refCounts, buffer) ;
    std::string str = buffer.str() ;

    PrintDebugFormat("%s", str.c_str()) ;
}

// A fully direct run would be a call straight to gSKI but supporting that is too dangerous
// due to the extra events and control logic surrounding the SML RunScheduler.
// So we compromise with a call directly to that scheduler, boosting performance over the standard "run" path
// which goes through the command line processor.
void KernelSML::DirectRun(char const* pAgentName, bool forever, int stepSize, int interleaveSizeIn, uint64_t count)
{
    KernelExecutionLock lock(this) ;

    smlRunStepSize interleaveSize = static_cast<smlRunStepSize>(interleaveSizeIn);

    RunScheduler* pScheduler = GetRunScheduler() ;
    smlRunFlags runFlags = sml_NONE ;

    // Decide on the type of run.
    smlRunStepSize runType = (forever) ? sml_DECIDE : static_cast<smlRunStepSize>(stepSize) ;

    // Decide how large of a step to run each agent before switching to the next agent
    pScheduler->VerifyStepSizeForRunType(forever, runType, interleaveSize) ;

    if (pAgentName)
    {
        AgentSML* pAgentSML = GetAgentSML(pAgentName);
        if (!pAgentSML)
        {
            return ;
        }

        runFlags = smlRunFlags(runFlags | sml_RUN_SELF) ;

        // Schedule just this one agent to run
        pScheduler->ScheduleAllAgentsToRun(false) ;
        pScheduler->ScheduleAgentToRun(pAgentSML, true) ;
    }
    else
    {
        runFlags = smlRunFlags(runFlags | sml_RUN_ALL) ;

        // Ask all agents to run
        pScheduler->ScheduleAllAgentsToRun(true) ;
    }

    // If we're running by decision cycle synchronize up the agents to the same phase before we start
    bool synchronizeAtStart = (runType == sml_DECIDE) ;

    // Do the run
    pScheduler->RunScheduledAgents(forever, runType, count, runFlags, smlRunStepSize(interleaveSize), synchronizeAtStart) ;
    return ;
}

bool KernelSML::IsLockedByAnotherThread() const
{
    std::thread::id owner = m_OwnerThread.load(std::memory_order_acquire) ;
    return owner != std::thread::id() && owner != std::this_thread::get_id() ;
}

void KernelSML::DirectStop(char const* pAgentName)
{
    soar_thread::Lock mapLock(m_pAgentMapMutex) ;
    if (pAgentName)
    {
        AgentMapIter iter = m_AgentMap.find(pAgentName) ;
        if (iter != m_AgentMap.end())
        {
            iter->second->Interrupt(sml_STOP_AFTER_DECISION_CYCLE) ;
        }
    }
    else
    {
        RequireSystemStop(true) ;
        for (AgentMapIter iter = m_AgentMap.begin() ; iter != m_AgentMap.end() ; ++iter)
        {
            iter->second->Interrupt(sml_STOP_AFTER_DECISION_CYCLE) ;
        }
    }
}

bool KernelSML::DirectIsSoarRunning() const
{
    return m_pRunScheduler ? m_pRunScheduler->IsRunning() : false ;
}
