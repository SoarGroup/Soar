/*************************************************************************
 * PLEASE SEE THE FILE "license.txt" (INCLUDED WITH THIS SOFTWARE PACKAGE)
 * FOR LICENSE AND COPYRIGHT INFORMATION.
 *************************************************************************/

/*************************************************************************
 *
 *  file:  soar_module.cpp
 *
 * =======================================================================
 * Description  :  Useful functions for Soar modules
 * =======================================================================
 */

#include "soar_module.h"

#include "agent.h"
#include "condition.h"
#include "decide.h"
#include "ebc.h"
#include "instantiation.h"
#include "slot.h"
#include "mem.h"
#include "output_manager.h"
#include "preference.h"
#include "print.h"
#include "soar_TraceNames.h"
#include "test.h"
#include "xml.h"
#include "working_memory_activation.h"
#include "working_memory.h"

namespace soar_module
{
    timer::timer(const char* new_name, agent* new_agent, timer_level new_level, predicate<timer_level>* new_pred, bool soar_control): named_object(new_name), thisAgent(new_agent), level(new_level), pred(new_pred)
    {
        stopwatch.set_enabled(soar_control ? &(new_agent->timers_enabled) : (NULL));
        reset();
    }

    /////////////////////////////////////////////////////////////
    // Utility functions
    /////////////////////////////////////////////////////////////

    wme* add_module_wme(agent* thisAgent, Symbol* id, Symbol* attr, Symbol* value, bool isSingleton, bool isArchModule)
    {
        slot* my_slot = make_slot(thisAgent, id, attr);
        if (isArchModule)
        {
            my_slot->isa_module_slot = true;
            if (my_slot->all_preferences != NIL)
            {
                std::string warn_msg;
                if (my_slot->all_preferences->inst && my_slot->all_preferences->inst->prod_name)
                {
                    thisAgent->outputManager->sprinta_sf(thisAgent, warn_msg,
                        "Warning: Production %y attempted to modify architectural module slot (%y ^%y); purging rogue preferences.\n",
                        my_slot->all_preferences->inst->prod_name, id, attr);
                }
                else
                {
                    thisAgent->outputManager->sprinta_sf(thisAgent, warn_msg,
                        "Warning: Attempted to modify architectural module slot (%y ^%y); purging rogue preferences.\n",
                        id, attr);
                }
                thisAgent->outputManager->printa(thisAgent, warn_msg.c_str());
                xml_generate_warning(thisAgent, warn_msg.c_str());

                while (my_slot->all_preferences != NIL)
                {
                    remove_preference_from_tm(thisAgent, my_slot->all_preferences);
                }
            }
            for (wme* w_old = my_slot->wmes; w_old != NIL; )
            {
                wme* next_w = w_old->next;
                if (!w_old->is_module_wme)
                {
                    remove_from_dll(my_slot->wmes, w_old, next, prev);
                    if (w_old->gds && (w_old->gds->goal != NIL))
                    {
                        gds_invalid_so_remove_goal(thisAgent, w_old);
                    }
                    remove_wme_from_wm(thisAgent, w_old);
                }
                w_old = next_w;
            }
            if (!my_slot->isa_context_slot && my_slot->changed)
            {
                dl_cons* dc = my_slot->changed;
                remove_from_dll(thisAgent->changed_slots, dc, next, prev);
                thisAgent->memoryManager->free_with_pool(MP_dl_cons, dc);
                my_slot->changed = NIL;
            }
        }
        wme* w = make_wme(thisAgent, id, attr, value, false);
        w->is_module_wme = isArchModule;

        insert_at_head_of_dll(my_slot->wmes, w, next, prev);
        add_wme_to_wm(thisAgent, w);
        if (isSingleton)
        {
            thisAgent->explanationBasedChunker->add_to_singletons(w);
        }
        return w;
    }

    void remove_module_wme(agent* thisAgent, wme* w)
    {
        slot* my_slot = find_slot(w->id, w->attr);

        if (my_slot)
        {
            remove_from_dll(my_slot->wmes, w, next, prev);

            if (w->gds)
            {
                if (w->gds->goal != NIL)
                {
                    gds_invalid_so_remove_goal(thisAgent, w);

                    /* NOTE: the call to remove_wme_from_wm will take care of checking if GDS should be removed */
                }
            }

            remove_wme_from_wm(thisAgent, w);

            if (my_slot->isa_module_slot)
            {
                bool has_arch_wme = false;
                for (wme* w_rem = my_slot->wmes; w_rem != NIL; w_rem = w_rem->next)
                {
                    if (w_rem->is_module_wme)
                    {
                        has_arch_wme = true;
                        break;
                    }
                }
                if (!has_arch_wme)
                {
                    my_slot->isa_module_slot = false;
                }
            }

            if (!my_slot->wmes && !my_slot->all_preferences)
            {
                mark_slot_for_possible_removal(thisAgent, my_slot);
            }
        }
    }

    void print_ambiguous_commands(agent* thisAgent, const std::string badCommand, const std::list<std::string> matched_name_list)
    {
        thisAgent->outputManager->printa_sf(thisAgent, "%?  Did you mean", badCommand.c_str());
        thisAgent->outputManager->display_ambiguous_command_error(thisAgent, matched_name_list);
    }

}

