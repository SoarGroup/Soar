#include "soar_instance.h"

#include "agent.h"
#include "memory_manager.h"
#include "output_manager.h"
#include "sml_Client.h"
#include "sml_AgentSML.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <iostream>
#include <mutex>

static std::recursive_mutex s_SoarInstanceMutex;
static std::atomic<bool> s_LaunchedByUnitTest(false);
static std::atomic<bool> s_TclEnabled(false);

Soar_Instance& Soar_Instance::Get_Soar_Instance()
{
    static Soar_Instance instance;
    return instance;
}

Soar_Instance::Soar_Instance()
{
    m_Kernel = NULL;
    m_Output_Manager = NULL;
    m_CLI = NULL;
    m_launched_by_unit_test = false;
    m_tcl_enabled = false;
    m_activeKernels = new std::vector<sml::Kernel*>();
    m_loadedLibraries = new std::unordered_map<std::string, Soar_Loaded_Library* >();
    m_agent_table = new std::unordered_map< std::string, sml::AgentSML* >();
}

bool Soar_Instance::is_Tcl_on()
{
    return s_TclEnabled.load(std::memory_order_acquire);
}

void Soar_Instance::configure_for_unit_tests()
{
    m_launched_by_unit_test = true;
    s_LaunchedByUnitTest.store(true, std::memory_order_release);
}

bool Soar_Instance::was_run_from_unit_test()
{
    return s_LaunchedByUnitTest.load(std::memory_order_acquire);
}

void Soar_Instance::Set_Kernel(sml::Kernel* pKernel)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    m_Kernel = pKernel;
}

void Soar_Instance::Set_OM(Output_Manager* pOutput_Manager)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    m_Output_Manager = pOutput_Manager;
}

void Soar_Instance::Set_CLI(cli::CommandLineInterface* pCLI)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    m_CLI = pCLI;
}

sml::Kernel* Soar_Instance::Get_Kernel()
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    return m_Kernel;
}

Output_Manager* Soar_Instance::Get_OM()
{
    return &Output_Manager::Get_OM();
}

cli::CommandLineInterface* Soar_Instance::Get_CLI()
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    return m_CLI;
}

void Soar_Instance::init_Soar_Instance(sml::Kernel* pKernel)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    if (pKernel)
    {
        m_activeKernels->erase(std::remove(m_activeKernels->begin(), m_activeKernels->end(), pKernel), m_activeKernels->end());
        m_activeKernels->push_back(pKernel);
    }
    m_Kernel = pKernel;

    /* -- Sets up the Output Manager -- */
    m_Output_Manager = &Output_Manager::Get_OM();
}

void Soar_Instance::Unregister_Kernel(sml::Kernel* pKernel)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    if (!pKernel)
    {
        return;
    }
    m_activeKernels->erase(std::remove(m_activeKernels->begin(), m_activeKernels->end(), pKernel), m_activeKernels->end());
    if (m_Kernel == pKernel)
    {
        m_Kernel = m_activeKernels->empty() ? NULL : m_activeKernels->back();
    }
}

Soar_Instance::~Soar_Instance()
{
    m_Kernel = NULL;

    m_activeKernels->clear();
    delete m_activeKernels;

    m_agent_table->clear();
    delete m_agent_table;

    for (std::unordered_map< std::string, Soar_Loaded_Library* >::iterator it = (*m_loadedLibraries).begin(); it != (*m_loadedLibraries).end(); ++it)
    {
        it->second->libMessageFunction("delete", NULL);
    }
    for (std::unordered_map< std::string, Soar_Loaded_Library* >::iterator it = (*m_loadedLibraries).begin(); it != (*m_loadedLibraries).end(); ++it)
    {
        delete it->second;
    }
    m_loadedLibraries->clear();
    delete m_loadedLibraries;
}


void Soar_Instance::Register_Library(sml::Kernel* pKernel, const char* pLibName, MessageFunction pMessageFunction)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    // Convert to lower case
    std::string lLibName(pLibName);
    std::transform(lLibName.begin(), lLibName.end(), lLibName.begin(), ::tolower);

    /* -- Store library information -- */
    std::unordered_map< std::string, Soar_Loaded_Library* >::iterator iter = (*m_loadedLibraries).find(lLibName);
    if (iter == (*m_loadedLibraries).end())
    {
        if (!pMessageFunction)
        {
            Output_Manager::Get_OM().print("Library did not pass in a message function.  Not registering.\n");
            return;
        }

        Soar_Loaded_Library* new_library = new Soar_Loaded_Library;
        new_library->libMessageFunction = pMessageFunction;
        new_library->isOn = false;
        (*m_loadedLibraries)[lLibName] = new_library;
    }
}

std::string Soar_Instance::Tcl_Message_Library(const char* pMessage)
{
    std::string lFullCommand("tcl ");
    lFullCommand.append(pMessage);
    return Message_Library(lFullCommand);
}

std::string Soar_Instance::Message_Library(std::string &pMessage)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    std::string resultString("CLI extension command failed.");
    Soar_Loaded_Library* libraryInfo;

    /* -- Convert command to lower case -- */
    std::string lFullCommand(pMessage);
    std::transform(lFullCommand.begin(), lFullCommand.end(), lFullCommand.begin(), ::tolower);

    /* -- Compose the library name = CLI extension name + SoarLib.
     *    Note that the LoadExternalLibrary command will take care of any platform-specific
     *    extensions. -- */
    std::string lCLIExtensionName = lFullCommand.substr(0, lFullCommand.find(' '));
    std::string lMessage = lFullCommand.substr(lCLIExtensionName.size() + 1, lFullCommand.size() - 1);
    lCLIExtensionName += "soarlib";

    std::unordered_map< std::string, Soar_Loaded_Library* >::iterator iter = (*m_loadedLibraries).find(lCLIExtensionName.c_str());
    if (iter == (*m_loadedLibraries).end())
    {
        if (!m_Kernel)
        {
            resultString = "Could not load library " + lCLIExtensionName + ": no local Soar kernel is active.";
            return resultString;
        }
        // load library
        std::string result = m_Kernel->LoadExternalLibrary(lCLIExtensionName.c_str());

        // zero length is success
        if (result.size() != 0)
        {
            resultString = "Could not load library " + lCLIExtensionName + ": " + result;
            return resultString;
        }
    }
    /* -- A new library will register itself, so it will now have a
     *    libraryInfo entry even if it was not found above. -- */
    libraryInfo = (*m_loadedLibraries)[lCLIExtensionName.c_str()];

    if (((lMessage == "on") && libraryInfo->isOn) || ((lMessage == "off") && !libraryInfo->isOn))
    {
        resultString = "CLI extension " + lCLIExtensionName + "is already " + lMessage + ".  Ignoring command.";
        return resultString;
    }
    if (lMessage == "off")
    {
        resultString = "Turning off CLI modules is currently disabled. Will be fixed in future version.  Restart Soar to turn off for now.";
        return resultString;
    }
    void* success = libraryInfo->libMessageFunction(lMessage.c_str(), NULL);
    if (!success)
    {
        resultString = "Message " + lMessage + " to CLI library " + lCLIExtensionName + " returned unsuccessful.";
        return resultString;
    }
    else
    {
        // Note that may be other possible messages in the future, so these
        // arent' the only two cases.
        if (lMessage == "on")
        {
            libraryInfo->isOn = true;
            resultString = "\n" + lCLIExtensionName + " is loaded and enabled.\n";
            Output_Manager::Get_OM().print(resultString.c_str());
            m_tcl_enabled = true; // This was intended to be general purpose, but currently only used for tcl
            s_TclEnabled.store(true, std::memory_order_release);
        }
        else if (lMessage == "off")
        {
            resultString = lCLIExtensionName + " has been deactivated.\n";
            Output_Manager::Get_OM().print(resultString.c_str());
            libraryInfo->isOn = false;
            m_tcl_enabled = false; // This was intended to be general purpose, but currently only used for tcl
            s_TclEnabled.store(false, std::memory_order_release);
        }
    }

    resultString.erase();
    return resultString;
}

void Soar_Instance::Register_Soar_AgentSML(char* pAgentName, sml::AgentSML* pSoarAgentSML)
{
    Output_Manager& om = Output_Manager::Get_OM();
    if (om.get_default_agent() == NULL)
    {
        om.set_default_agent(pSoarAgentSML->GetSoarAgent());
    }

    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    (*m_agent_table)[std::string(pAgentName)] = pSoarAgentSML;
}

void Soar_Instance::Delete_Agent(char* pAgentName)
{
    Output_Manager& om = Output_Manager::Get_OM();
    agent* defaultAgent = om.get_default_agent();
    bool update_OM = (defaultAgent != NULL && strcmp(defaultAgent->name, pAgentName) == 0);
    if (update_OM)
    {
        om.clear_default_agent();
    }

    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    std::unordered_map< std::string, sml::AgentSML* >::iterator iter = (*m_agent_table).find(pAgentName);
    if (iter != (*m_agent_table).end())
    {
        (*m_agent_table).erase(iter);
    }
}

void Soar_Instance::Print_Agent_Table()
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    Output_Manager& om = Output_Manager::Get_OM();
    om.print("------------------------------------\n");
    om.print("------------ Agent Table -----------\n");
    om.print("------------------------------------\n");
    for (std::unordered_map< std::string, sml::AgentSML* >::iterator it = (*m_agent_table).begin(); it != (*m_agent_table).end(); ++it)
    {
        om.print_sf("%s -> %s\n", it->first.c_str(), it->second->GetSoarAgent()->name);
    }
}

sml::AgentSML* Soar_Instance::Get_Agent_Info(const char* pAgentName)
{
    std::lock_guard<std::recursive_mutex> lock(s_SoarInstanceMutex);
    std::unordered_map< std::string, sml::AgentSML* >::iterator iter = (*m_agent_table).find(pAgentName);
    if (iter != (*m_agent_table).end())
    {
        return iter->second;
    }
    return NULL;
}

void Soar_Instance::CLI_Debug_Print(const char* text)
{
    Output_Manager::Get_OM().debug_print(DT_DEBUG, text);
}

void configure_for_unit_tests()
{
    Soar_Instance::Get_Soar_Instance().configure_for_unit_tests();
    Output_Manager::Get_OM().set_output_params_global(false);
    debug_set_mode_info(Output_Manager::Get_OM().mode_info, false);
}

void configure_agent_for_unit_tests(agent* testAgent)
{
    agent* thisAgent = testAgent ? testAgent : Output_Manager::Get_OM().get_default_agent();
    if (thisAgent)
    {
        thisAgent->output_settings->set_output_params_agent(false);
    }
}
/* -- The following is a bit of a hack used to get Tcl access
 *    to Soar data structures via SWIG proxy functions. -- */

Soar_Instance* getSoarInstance()
{
    return &(Soar_Instance::Get_Soar_Instance());
}

Output_Manager* getOM()
{
    return &(Output_Manager::Get_OM());
}
