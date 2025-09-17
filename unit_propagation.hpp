#ifndef unit_propagation_hpp
#define unit_propagation_hpp

#include "common.hpp"
#include <vector>

bool is_variable_satisfied(int variable, int value){
    int is_variable_positive = variable > 0 ? 1 : 0;
    return is_variable_positive == value;
}

int variable_index(int variable){
    return abs(variable) * 2 + (variable < 0 ? -1 : 0);
}

class AdjacencyListPropagation : public UnitPropagation {
    // Adjacency list representation of the formula
    // _, -1, 1, -2, 2, -3, 3, ...
    std::vector<std::vector<Clause*>> adjacency_list;
    struct ClauseSatisfaction {
        // Number literals assigned false and true
        int zero_literals;
        int one_literals;
    };
    std::vector<ClauseSatisfaction> clause_satisfaction;
    int number_of_variables;
    public:
    AdjacencyListPropagation(ClausesList& clauses, int number_of_variables)
            : number_of_variables(number_of_variables){
        adjacency_list.resize(number_of_variables * 2 + 1);
        clauses_to_proccess.reserve(clauses.size());
        clause_satisfaction.resize(clauses.size(), {0, 0});
        for (auto& clause : clauses.clauses){
            for (auto literal : clause->literals){
                adjacency_list[variable_index(literal)].push_back(clause.get());
            }
        }
    }

    Clause* propagate(ClausesList& clauses, Assigment& assigment) override {
        while(!clauses_to_proccess.empty()){
            auto clause = remove_clause_to_proccess();
            int zero_literals = clause_satisfaction[clause->clause_id].zero_literals;
            int one_literals = clause_satisfaction[clause->clause_id].one_literals;
            if (zero_literals == clause->literals.size()){
                // Clause is unsatisfied
                return clause;
            }
            if (one_literals >= 1){
                // Clause is satisfied
                continue;
            }

            if (clause->literals.size() - zero_literals != 1)
                continue;

            for (auto literal : clause->literals){
                int variable = abs(literal);
                if (assigment[variable] != UNASSIGNED){
                    continue;
                }

                int value = literal > 0 ? 1 : 0;
                assigment.assign(variable, value, clause);
                break;
            }
        }

        return nullptr;                    
    }

    void assign(int variable, const std::vector<int>& assigment) override {
        int value = assigment[variable];
        for (int val = 0; val < 2; val++){
            for (auto clause : adjacency_list[variable*2 + val - 1]){
                if (value != val){
                    clause_satisfaction[clause->clause_id].zero_literals++;

                    if (clause->literals.size() - clause_satisfaction[clause->clause_id].zero_literals <= 1){
                        // Unit clause or validate clause
                        add_clause_to_proccess(clause);
                    }
                }else{
                    clause_satisfaction[clause->clause_id].one_literals++;
                }
            }
        }
    }

    void unassign(int variable, const std::vector<int>& assigment) override {
        int value = assigment[variable];
        for (int val = 0; val < 2; val++){
            for (auto clause : adjacency_list[variable*2 + val - 1]){
                if (value != val){
                    clause_satisfaction[clause->clause_id].zero_literals--;
                }else{
                    clause_satisfaction[clause->clause_id].one_literals--;
                }
            }
        }
        clauses_to_proccess.clear();
    }

    void add_new_clause(Clause* clause, Assigment& assigment) override {
        for (auto literal : clause->literals){
            adjacency_list[variable_index(literal)].push_back(clause);
        }
        // new learned clause is not satisfied
        ClauseSatisfaction to_insert = {(int)clause->literals.size(), 0};
        if(clause->clause_id == clause_satisfaction.size())
            clause_satisfaction.push_back(to_insert);
        else
            clause_satisfaction[clause->clause_id] = to_insert;
    }

    void delete_clause(Clause* clause) override {
        for (auto literal : clause->literals){
            auto& adj_list = adjacency_list[variable_index(literal)];
            for(auto i = adj_list.size() - 1; i >= 0; i--){
                if(adj_list[i] == clause){
                    adj_list[i] = adj_list.back();
                    adj_list.pop_back();
                    break;
                }
            }
        }
    }
};

class WatchLiteralsPropagation : public UnitPropagation {
    std::vector<std::pair<int, int>> watch_variables;
    // which variables are watched by which clauses
    std::vector<std::vector<Clause*>> watch_clauses;

    public:
    WatchLiteralsPropagation(ClausesList& clauses, int number_of_variables){
        watch_clauses.resize(number_of_variables * 2 + 1);
        clauses_to_proccess.reserve(clauses.size());
        watch_variables.reserve(clauses.size());
        for (auto& clause : clauses.clauses){
            watch_clauses[variable_index(clause->literals[0])].push_back(clause.get());

            if(clause->literals.size() == 1){
                watch_variables.push_back({0, 0});
            }else{
                watch_clauses[variable_index(clause->literals[1])].push_back(clause.get());
                watch_variables.push_back({0, 1});
            }
        }
    }

    Clause* propagate(ClausesList& clauses, Assigment& assigment) override {
        while(!clauses_to_proccess.empty()){
            auto clause = remove_clause_to_proccess();
            auto& watch_var = watch_variables[clause->clause_id].first;
            auto& other_watch_var = watch_variables[clause->clause_id].second;

            int raw_variable = clause->literals[watch_var];
            int other_raw_variable = clause->literals[other_watch_var];

            int var_assigment = assigment[abs(raw_variable)];
            int other_assigned_var = assigment[abs(other_raw_variable)];
            
            // skip satisfied clauses
            if (is_variable_satisfied(raw_variable, var_assigment)
                    || is_variable_satisfied(other_raw_variable, other_assigned_var)){
                continue;
            }

            if((var_assigment == UNASSIGNED && other_assigned_var != UNASSIGNED)
                || (clause->literals.size() == 1 && var_assigment == UNASSIGNED)){
                // Unit clause
                assigment.assign(abs(raw_variable), raw_variable < 0 ? 0 : 1, clause);
            }else if(var_assigment != UNASSIGNED && other_assigned_var == UNASSIGNED){
                // Unit clause
                assigment.assign(abs(other_raw_variable), other_raw_variable < 0 ? 0 : 1, clause);
            }else if(var_assigment != UNASSIGNED && other_assigned_var != UNASSIGNED) {
                // Unsatisfied clause
                return clause;
            }
        }

        return nullptr;                    
    }

    void assign(int variable, const std::vector<int>& assigment) override {
        int assigned_value = assigment[variable];
        // update unsatisfied variables
        // for example for variable 1 and value 1 -> update -1 (unsatisfied literals)
        int index_variable = variable_index(variable * (assigned_value == 0 ? 1 : -1));
        for(int i = 0; i < watch_clauses[index_variable].size(); i++){
            auto& clause = watch_clauses[index_variable][i];
            auto& watch_var = watch_variables[clause->clause_id].first;
            auto& other_watch_var = watch_variables[clause->clause_id].second;

            if (abs(clause->literals[watch_var]) != variable){
                std::swap(watch_var, other_watch_var);
            }

            // watch_var is never satisfied
            if (is_variable_satisfied(clause->literals[other_watch_var], assigment[abs(clause->literals[other_watch_var])])){
                // Clause is satisfied
                // When at least one of the watched variables is satisfied then
                // we don't need to maintain the second watched variable
                // to point on unassigned or satisfied variable
                continue;
            }

            int var_iter = watch_var;
            while(true){
                int new_watched_var = clause->literals[var_iter];
                int new_var_assigment = assigment[abs(new_watched_var)];
                if (var_iter == other_watch_var){
                    // Just skip
                }else if (new_var_assigment == UNASSIGNED
                    || is_variable_satisfied(new_watched_var, new_var_assigment)){
                    // Unassigned variable
                    watch_var = var_iter;

                    if (new_var_assigment == UNASSIGNED)
                        add_clause_to_proccess(clause);

                    // Register new variable that is watched by this clause
                    watch_clauses[variable_index(new_watched_var)].push_back(clause);
                    watch_clauses[index_variable][i] = watch_clauses[index_variable].back();
                    watch_clauses[index_variable].pop_back();
                    i--;

                    break;
                }
                var_iter = (var_iter + 1) % clause->literals.size();

                if (var_iter == watch_var){
                    // Cannot find satisfied literal or unassigned variable
                    add_clause_to_proccess(clause);

                    int other_assigned_var = assigment[abs(clause->literals[other_watch_var])];
                    
                    if (other_assigned_var != UNASSIGNED
                        && !is_variable_satisfied(clause->literals[other_watch_var], other_assigned_var)){
                        // conflict
                        return;
                    }

                    break;
                }
            }
        }
    }

    void unassign(int variable, const std::vector<int>& assigment) override {
        clauses_to_proccess.clear();
    }

    void add_new_clause(Clause* clause, Assigment& assigment) override {
        if (clause->literals.size() == 1){
            std::pair<int, int> to_insert = {0, 0};
            if(clause->clause_id == watch_variables.size()){
                watch_variables.push_back(to_insert);
            }else{
                watch_variables[clause->clause_id] = to_insert;
            }
            watch_clauses[variable_index(clause->literals[0])].push_back(clause);
            return;
        }

        std::vector<std::pair<int, int>> pairs;
        for (int i = 0; i < clause->literals.size(); i++){
            pairs.emplace_back(
                -assigment.assigned_position(abs(clause->literals[i])),
                i
            );
        }
        std::sort(pairs.begin(), pairs.end());

        std::pair<int, int> to_insert = {pairs[0].second, pairs[1].second};
        if(clause->clause_id == watch_variables.size()){
            watch_variables.push_back(to_insert);
        }else{
            watch_variables[clause->clause_id] = to_insert;
        }
        watch_clauses[variable_index(clause->literals[to_insert.first])].push_back(clause);
        watch_clauses[variable_index(clause->literals[to_insert.second])].push_back(clause);
    }

    void delete_clause(Clause* clause) override {
        auto [idx_var1, idx_var2] = watch_variables[clause->clause_id];
        int var1 = clause->literals[idx_var1];
        int var2 = clause->literals[idx_var2];
        int start = var1 == var2 ? 1 : 0;
        for(int i = start; i < 2; i++){
            auto& clauses = watch_clauses[variable_index(var1)];
            for(int i = 0; i < clauses.size(); i++){
                if (clauses[i] == clause){
                    clauses[i] = clauses.back();
                    clauses.pop_back();
                    break;
                }
            }

            std::swap(var1, var2);
        }
    }
};

#endif