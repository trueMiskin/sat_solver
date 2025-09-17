#ifndef CLAUSE_LEARNING_HPP
#define CLAUSE_LEARNING_HPP

#include "common.hpp"
#include <set>

class ClauseLearning {
    protected:
    size_t lbd_limit, short_clause_limit;
    virtual ~ClauseLearning() = default;
    public:
    ClauseLearning(size_t lbd_limit, size_t short_clause_limit) :
        lbd_limit(lbd_limit), short_clause_limit(short_clause_limit) {}
    
    // Learn new clause from the conflict
    virtual Backtrack learn(Clause* conflict, Assigment& assigment,
        ClausesList& clauses) = 0;
    
    // returns true if the clause was added to the solver
    bool add_clause_to_solver(std::vector<int>&& literals,
            ClausesList& clauses,
            Assigment& assigment){
        
        if (literals.size() > short_clause_limit)
            return false;

        std::set<int> decision_levels;
        for(auto literal : literals){
            decision_levels.insert(assigment.get_decision_level(abs(literal)));
        }

        if (decision_levels.size() > lbd_limit){
            return false;
        }

        Clause* added_clause = clauses.add_new_clause(std::move(literals), assigment.statistics);
        assigment.unit_propagation->add_new_clause(added_clause, assigment);

        return true;
    }
};

class NoLearning : public ClauseLearning {
    public:
    NoLearning() : ClauseLearning(0, 0) {}

    Backtrack learn(Clause* conflict, Assigment& assigment, ClausesList& clauses) override {
        return {assigment.decision_level, false};
    }
};

class FirstUIP : public ClauseLearning {
    std::pair<int, int> _first_uip_helper(Clause& clause, Assigment& assigment){
        int variables_with_decision_level = 0;
        int last_assigned_position = -1, last_assigned_literal = -1;
        for (auto literal : clause.literals){
            int variable = abs(literal);
            if (assigment.get_decision_level(variable) == assigment.decision_level){
                variables_with_decision_level++;
                if(assigment.assigned_position(variable) > last_assigned_position){
                    last_assigned_position = assigment.assigned_position(variable);
                    last_assigned_literal = literal;
                }
            }
        }
        return {variables_with_decision_level, last_assigned_literal};
    }

    Clause _resolution(Clause& clause1, Clause* clause2, int literal){
        std::set<int> literals;
        for (auto l : clause1.literals){
            if (l != literal){
                literals.insert(l);
            }
        }
        for (auto l : clause2->literals){
            if (l != -literal){
                literals.insert(l);
            }
        }
        std::vector<int> res;
        res.insert(res.end(), literals.begin(), literals.end());
        return Clause{res, 0};
    }

    public:
    FirstUIP(size_t lbd_limit, size_t short_clause_limit) :
        ClauseLearning(lbd_limit, short_clause_limit) {}

    Backtrack learn(Clause* conflict, Assigment& assigment, ClausesList& clauses) override {
        int variables_with_decision_level = 0;
        int last_assigned_literal = -1;
        Clause learned_clause = *conflict;
        std::tie(variables_with_decision_level, last_assigned_literal) = _first_uip_helper(learned_clause, assigment);
        while(variables_with_decision_level > 1){
            learned_clause = _resolution(
                learned_clause,
                assigment.get_antecedent(abs(last_assigned_literal)),
                last_assigned_literal
            );
            std::tie(variables_with_decision_level, last_assigned_literal) = _first_uip_helper(learned_clause, assigment);
        }

        int biggest_decision_level = 0;
        int second_biggest_decision_level = 0;
        for (auto literal : learned_clause.literals){
            int decision_level = assigment.get_decision_level(abs(literal));
            if (decision_level > biggest_decision_level){
                second_biggest_decision_level = biggest_decision_level;
                biggest_decision_level = decision_level;
            }else if (decision_level > second_biggest_decision_level){
                second_biggest_decision_level = decision_level;
            }
        }

        bool added = add_clause_to_solver(std::move(learned_clause.literals), clauses, assigment);
        // decision_levels[0] is equal to assigment.decision_level
        // added_clause is assertive clause
        // -> return Assertion level <==> the second highest decision level
        // (Assertive clause is unit after backtracking to assertion level)

        // +1 because we should return at which level we should made new decision
        if (added)
            return {second_biggest_decision_level + 1, true};
        else
            return {biggest_decision_level, false};
    }
};

#endif