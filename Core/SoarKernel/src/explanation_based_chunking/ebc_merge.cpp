#include "ebc.h"

#include "agent.h"
#include "condition.h"
#include "instantiation.h"
#include "print.h"
#include "test.h"
#include "explanation_memory.h"

#include <map>
#include <tuple>

void Explanation_Based_Chunker::clear_merge_map()
{
    cond_merge_map->clear();
}

void Explanation_Based_Chunker::merge_values_in_conds(condition* pDestCond, condition* pSrcCond)
{
    bool has_subgoal_result = false;
    if ((m_rule_type == ebc_justification) && ebc_settings[SETTING_EBC_LEARNING_ON] && (m_goal_level > TOP_GOAL_LEVEL))
    {
        for (preference* r = m_results; r != NIL; r = r->next_result)
        {
            if (r->id->id->level > TOP_GOAL_LEVEL)
            {
                has_subgoal_result = true;
                break;
            }
        }
    }
    copy_non_identical_tests(thisAgent, &(pDestCond->data.tests.id_test), pSrcCond->data.tests.id_test, has_subgoal_result);
    copy_non_identical_tests(thisAgent, &(pDestCond->data.tests.attr_test), pSrcCond->data.tests.attr_test, has_subgoal_result);
    copy_non_identical_tests(thisAgent, &(pDestCond->data.tests.value_test), pSrcCond->data.tests.value_test, has_subgoal_result);
    thisAgent->explanationMemory->increment_stat_merged_conditions();
}

condition* Explanation_Based_Chunker::get_previously_seen_cond(condition* pCond)
{
    triple_merge_map::iterator          iter_id;
    sym_to_sym_to_cond_map::iterator    iter_attr;
    sym_to_cond_map::iterator           iter_value;

    iter_id = cond_merge_map->find(pCond->data.tests.id_test->eq_test->data.referent);
    if (iter_id != cond_merge_map->end())
    {
        iter_attr = iter_id->second.find(pCond->data.tests.attr_test->eq_test->data.referent);
        if (iter_attr != iter_id->second.end())
        {
            iter_value = iter_attr->second.find(pCond->data.tests.value_test->eq_test->data.referent);
            if (iter_value != iter_attr->second.end())
            {
                return iter_value->second;
            }
        }
    }
    return NULL;
}


/* -- Variablization_Manager::merge_conditions
 *
 *    Requires: Variablized condition list that does not have any conjunctive
 *              tests containing multiple equality tests
 *    Modifies: m_lhs list (may delete entries and move non-equality tests
 *              to other conditions)
 *    Effects:  This function merges redundant conditions in a condition list
 *              by combining constraints of conditions that share identical
 *              equality tests for all three elements of the condition.  At this
 *              point the conditions are variablized, so it is merging based
 *              on the unified variables, not the wmes matched.
 * -- */

void Explanation_Based_Chunker::merge_conditions()
{
    bool preserve_substate_identities = false;
    if ((m_rule_type == ebc_justification) && ebc_settings[SETTING_EBC_LEARNING_ON] && (m_goal_level > TOP_GOAL_LEVEL))
    {
        for (preference* r = m_results; r != NIL; r = r->next_result)
        {
            if (r->id->id->level > TOP_GOAL_LEVEL)
            {
                preserve_substate_identities = true;
                break;
            }
        }
    }

    using CondMergeKey = std::tuple<Symbol*, uint64_t, Symbol*, uint64_t, Symbol*, uint64_t, bool>;
    std::map<CondMergeKey, condition*> seen_conds;

    condition* found_cond, *next_cond, *last_cond = NULL;
    for (condition* cond = m_lhs; cond;)
    {
        next_cond = cond->next;
        if (cond->type == POSITIVE_CONDITION)
        {
            test id_eq = cond->data.tests.id_test->eq_test;
            test attr_eq = cond->data.tests.attr_test->eq_test;
            test val_eq = cond->data.tests.value_test->eq_test;
            CondMergeKey key(
                id_eq->data.referent,
                preserve_substate_identities ? id_eq->inst_identity : 0,
                attr_eq->data.referent,
                preserve_substate_identities ? attr_eq->inst_identity : 0,
                val_eq->data.referent,
                preserve_substate_identities ? val_eq->inst_identity : 0,
                cond->test_for_acceptable_preference);

            auto it = seen_conds.find(key);
            found_cond = (it != seen_conds.end()) ? it->second : NULL;
            if (found_cond)
            {
                merge_values_in_conds(found_cond, cond);

                /* -- Delete the redundant condition -- */
                if (last_cond)
                {
                    /* -- Not at the head of the list -- */
                    last_cond->next = cond->next;
                    deallocate_condition(thisAgent, cond);
                    if (last_cond->next)
                    {
                        last_cond->next->prev = last_cond;
                    }
                    cond = last_cond;
                }
                else
                {
                    /* -- At the head of the list.  This probably can never
                     *    occur since the head of the list will never be found
                     *    as a previously seen condition.  -- */
                    m_lhs = cond->next;
                    deallocate_condition(thisAgent, cond);
                    if (m_lhs && m_lhs->next)
                    {
                        m_lhs->next->prev = m_lhs;
                    }
                    /* -- This will cause last_cond to be set to  NULL, indicating we're
                     *    at the head of the list -- */
                    cond = NULL;
                }
            }
            else
            {
                seen_conds.emplace(key, cond);
            }
        }
        else
        {
            /* Search previous conditions for identical NC or NCC.
             *
             * I think identical NCCs might be impossible since collecting the grounds uses a
             * hash table to avoid adding the same NCC twice.
             *
             * We might be able to handle NCs with positive conditions if somehow store a flag
             * that indicates the type of the condition in the merge map.  Would need to use a
             * more complex data structure.
             */

        }
        last_cond = cond;
        cond = next_cond;
    }

    clear_merge_map();
}
