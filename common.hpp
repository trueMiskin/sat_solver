#ifndef COMMON_HPP
#define COMMON_HPP

#include<vector>
#include<cassert>
#include<chrono>
#include<memory>
#include<climits>

struct Clause{
    std::vector<int> literals;
    size_t clause_id;
    double activity = 0;
};

struct Statistics {
    unsigned long long int decisions = 0;
    unsigned long long int propagations = 0;
    unsigned long long int learned_clauses = 0;
    unsigned long long int deleted_clauses = 0;
    std::chrono::time_point<std::chrono::high_resolution_clock> start;
    std::chrono::time_point<std::chrono::high_resolution_clock> end;

    void start_timer(){
        start = std::chrono::high_resolution_clock::now();
    }

    void end_timer(){
        end = std::chrono::high_resolution_clock::now();
    }
};

class ClausesList {
    public:
    std::vector<size_t> deleted_clauses;
    std::vector<bool> is_deleted;
    std::vector<std::unique_ptr<Clause>> clauses;
    unsigned int initial_clause_number = UINT_MAX;

    Clause* add_clause(std::vector<int>&& clause_literals){
        Clause* clause_ptr;
        if (deleted_clauses.empty()){
            auto clause = std::make_unique<Clause>(Clause{std::move(clause_literals), clauses.size()});
            clause_ptr = clause.get();
            clauses.push_back(std::move(clause));
            is_deleted.push_back(false);
        }else{
            size_t index = deleted_clauses.back();
            auto clause = std::make_unique<Clause>(Clause{std::move(clause_literals), index});
            clause_ptr = clause.get();
            clauses[index] = std::move(clause);
            is_deleted[index] = false;
            deleted_clauses.pop_back();
        }
        return clause_ptr;
    }

    // Adds clause to the list and increments learned_clauses
    Clause* add_new_clause(std::vector<int>&& clause_literals, Statistics& statistics){
        Clause* clause = add_clause(std::move(clause_literals));
        statistics.learned_clauses++;
        return clause;
    }

    void delete_clause(size_t index){
        assert((index >= initial_clause_number) && "Deleting wrong clause!");
        assert((!is_deleted[index]) && "Deleting already deleted clause!");
        deleted_clauses.push_back(index);
        is_deleted[index] = true;
    }

    Clause* operator[](size_t i){
        assert((!is_deleted[i]) && "Accessing deleted clause!");
        return clauses[i].get();
    }

    size_t size() const {
        return clauses.size();
    }
};

constexpr int UNASSIGNED = -1;

struct Assigment;

class UnitPropagation{
    protected:
    std::vector<Clause*> clauses_to_proccess;

    virtual ~UnitPropagation() = default;
    public:

    // Unit propagation
    // Returns true if the conflict is found
    virtual Clause* propagate(ClausesList& clauses, Assigment& assigment) = 0;
    virtual void assign(int variable, const std::vector<int>& assigment){}
    virtual void unassign(int variable, const std::vector<int>& assigment){}

    virtual void add_new_clause(Clause* clause, Assigment& assigment) = 0;
    virtual void delete_clause(Clause* clause) = 0;

    void add_clause_to_proccess(Clause* clause){
        clauses_to_proccess.push_back(clause);
    }

    Clause* remove_clause_to_proccess(){
        auto clause = clauses_to_proccess.back();
        clauses_to_proccess.pop_back();
        return clause;
    }
};

constexpr int NO_VARIABLE = -1;

class VariableHeuristics {
    public:
    virtual ~VariableHeuristics() = default;
    virtual void insert_all_variables() = 0;
    virtual void var_decay_bump() = 0;
    virtual void increase_var_activity(Clause* clause) = 0;
    // Returns -1 if there are no more variables
    virtual int get_next(Assigment& assigment) = 0;
    virtual void return_variable(int variable) = 0;
};

class Assigment {
    struct AssigmentInfo {
        int literal;
        int decision_level;
    };
    // index 0 is not used
    std::vector<int> assigment;
    std::vector<AssigmentInfo> assigment_info;
    std::vector<int> reverse_lookup;
    std::vector<Clause*> antecedent_clause;

    public:
    int decision_level = 0;
    UnitPropagation* unit_propagation;
    Statistics& statistics;
    Assigment(int n, UnitPropagation* unit_propagation,
        Statistics& statistics) : assigment(n+1, UNASSIGNED),
        unit_propagation(unit_propagation),
        statistics(statistics),
        reverse_lookup(n+1, -1),
        antecedent_clause(n+1, nullptr) {}

    void assign(int variable, int value, Clause* antecedent){
        assert( (assigment[variable] == UNASSIGNED) && "Variable is already assigned");
        assigment[variable] = value;

        reverse_lookup[variable] = assigment_info.size();
        antecedent_clause[variable] = antecedent;
        assigment_info.push_back({variable, decision_level});

        unit_propagation->assign(variable, assigment);

        if (antecedent != nullptr)
            statistics.propagations++;
    }

    void rollback(int decision_level, VariableHeuristics* variable_heuristics){
        while(!assigment_info.empty() && assigment_info.back().decision_level >= decision_level){
            unit_propagation->unassign(assigment_info.back().literal, assigment);
            assigment[assigment_info.back().literal] = UNASSIGNED;
            reverse_lookup[assigment_info.back().literal] = -1;
            antecedent_clause[assigment_info.back().literal] = nullptr;
            variable_heuristics->return_variable(assigment_info.back().literal);
            
            assigment_info.pop_back();
        }
    }

    int operator[](int i) const {
        return assigment[i];
    }

    size_t size() const {
        return assigment.size();
    }

    void increase_decision_level(){
        decision_level++;
    }

    void decrease_decision_level(){
        decision_level--;
    }

    int get_decision_level(int variable){
        return assigment_info[reverse_lookup[variable]].decision_level;
    }

    int assigned_position(int variable){
        return reverse_lookup[variable];
    }

    Clause* get_antecedent(int variable){
        return antecedent_clause[variable];
    }
};

struct Backtrack {
    // backtrack to which decision level where we should made new decision
    int backtrack_to;
    // if we should immediately return from backtrack_to level
    bool immediate_return;
};

#endif