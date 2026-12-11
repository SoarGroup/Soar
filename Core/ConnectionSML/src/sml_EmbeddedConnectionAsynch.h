/////////////////////////////////////////////////////////////////
// EmbeddedConnectionAsynch class
//
// Author: Douglas Pearson, www.threepenny.net
// Date  : August 2004
//
// This class represents a logical connection between two entities that are communicating
// via SML (a form of XML).  In the embedded case that this class represents, both entities
// are within the same process.
//
/////////////////////////////////////////////////////////////////

#ifndef SML_EMBEDDEDCONNECTION_ASYNCH_H
#define SML_EMBEDDEDCONNECTION_ASYNCH_H

#include "sml_Connection.h"
#include "sml_EmbeddedConnection.h"
#include "thread_Event.h"
#include <unordered_map>

namespace sml
{

// This version makes asynchronous calls, which means commands are stored
// in a queue and are actually executed on a different thread in the server (kernel).
    class EXPORT EmbeddedConnectionAsynch : public EmbeddedConnection
    {
        public:
            static EmbeddedConnection* CreateEmbeddedConnectionAsynch()
            {
                return new EmbeddedConnectionAsynch() ;
            }
            
        protected:
            // Clients should not use this.  Use Connection::CreateEmbeddedConnection instead.
            // Making it protected so you can't accidentally create one like this.
            EmbeddedConnectionAsynch() { }
            
            /** Exact map of awaited message IDs -> received ack XML (NULL while still in flight) */
            std::unordered_map<std::string, soarxml::ElementXML*> m_PendingResponses ;
            
            /** Ensures only one thread accesses the response map at a time **/
            soar_thread::Mutex  m_ListMutex ;
            
            /** An event object which we use to have one thread sleep while waiting for another thread to drop off a response to a message */
            soar_thread::Event  m_WaitEvent ;
            
            /** Separate event for EventThread so it never steals response wakeups from GetResponseForID */
            soar_thread::Event  m_EventThreadWaitEvent ;
            
            /** Adds the message to the queue, taking ownership of it at the same time */
            void AddResponseToList(soarxml::ElementXML* pResponse) ;
            soarxml::ElementXML* IsResponseInList(char const* pID) ;
            
            bool DoesResponseMatch(soarxml::ElementXML* pResponse, char const* pID) ;
            
        public:
            virtual ~EmbeddedConnectionAsynch() ;
            
            // Commands are added to this queue that this connection will
            // process in the future.  E.g. A client would use this call to add
            // a command to the queue that the kernel would then execute.
            void AddToIncomingMessageQueue(ElementXML_Handle hMsg)
            {
                {
                    // Make sure only one thread modifies the message queue at a time.
                    soar_thread::Lock lock(&m_IncomingMutex) ;
                    m_IncomingMessageQueue.push(hMsg) ;
                }
                
                // Wake up anybody who's waiting for a response or event
                m_WaitEvent.TriggerEvent() ;
                m_EventThreadWaitEvent.TriggerEvent() ;
                if (m_pWakeCallback)
                {
                    m_pWakeCallback(m_pWakeData) ;
                }
            }
            
            virtual bool HasPendingIncomingMessages()
            {
                soar_thread::Lock lock(&m_IncomingMutex) ;
                return !m_IncomingMessageQueue.empty() ;
            }
            
            virtual bool WaitForIncomingMessages(int secondsWait, int millisecondsWait)
            {
                if (HasPendingIncomingMessages() || IsClosed())
                {
                    return true ;
                }
                return m_EventThreadWaitEvent.WaitForEvent(secondsWait, millisecondsWait) ;
            }
            
            virtual void WakeUpWaiters()
            {
                m_WaitEvent.TriggerEvent() ;
                m_EventThreadWaitEvent.TriggerEvent() ;
            }
            
            virtual bool IsAsynchronous()
            {
                return true ;
            }
            virtual void SendMsg(soarxml::ElementXML* pMsg) ;
            virtual soarxml::ElementXML* GetResponseForID(char const* pID, bool wait) ;
            virtual void BeginAwaitingResponse(char const* pID) ;
            virtual void EndAwaitingResponse(char const* pID) ;
            virtual bool ReceiveMessages(bool allMessages) ;
    } ;
    
    
} // End of namespace

#endif // SML_EMBEDDEDCONNECTION_H
