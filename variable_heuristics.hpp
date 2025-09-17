#ifndef VARIABLE_HEURISTICS_HPP
#define VARIABLE_HEURISTICS_HPP

#include "heap.hpp"
#include "common.hpp"

struct VarOrderLt {
    const std::vector<double>&  activity;
    bool operator() (int x, int y) const { return activity[x] > activity[y]; }
    VarOrderLt(const std::vector<double>&  act) : activity(act) { }
};

class HeapBasedHeuristic : public VariableHeuristics {
    protected:
    std::vector<double> activity;
    Heap<VarOrderLt> heap;
    public:
    HeapBasedHeuristic(int number_of_variables) :
            activity(number_of_variables+1, 0),
            heap(number_of_variables, VarOrderLt(activity)) {}
    
    void insert_all_variables() override {
        for(size_t i = 1; i < activity.size(); i++){
            return_variable(i);
        }
    }

    int get_next(Assigment& assigment) override {
        while(!heap.empty()){
            int variable = heap.remove_min();
            if (assigment[variable] == UNASSIGNED)
                return variable;
        }
        return NO_VARIABLE;
    }

    void return_variable(int variable) override{
        if (!heap.inHeap(variable))
            heap.insert(variable);
    }
};

class SequentialVariableHeuristics : public HeapBasedHeuristic {
    public:
    SequentialVariableHeuristics(int number_of_variables) :
            HeapBasedHeuristic(number_of_variables) {
        for(size_t i = 1; i <= number_of_variables; i++){
            activity.at(i) = (int)i * -1;
        }
    }

    void var_decay_bump() override {}

    void increase_var_activity(Clause* clause) override {}
};

class StaticJeroslowWang : public HeapBasedHeuristic {
    public:
    StaticJeroslowWang(int number_of_variables, ClausesList& clauses) :
            HeapBasedHeuristic(number_of_variables) {
        for(auto& clause : clauses.clauses){
            double clause_activity = (double) 1 / (1 << clause->literals.size());
            for(auto literal : clause->literals){
                int variable = abs(literal);
                activity[variable] += clause_activity;
            }
        }
    }

    void var_decay_bump() override {}

    void increase_var_activity(Clause* clause) override {}
};

// Variable State Independent Decaying Sum (VSIDS) heuristic
class VSIDS : public HeapBasedHeuristic {
    double bump_value = 1;
    double bump_decay;

    public:
    VSIDS(int number_of_variables, double bump_decay) :
            HeapBasedHeuristic(number_of_variables),
            bump_decay(bump_decay) {}

    void var_decay_bump() override { bump_value *= (1 / bump_decay); }

    void increase_var_activity(Clause* clause) override {
        for(auto literal : clause->literals){
            increase_var_activity(abs(literal));
        }
    }

    void increase_var_activity(int variable){
        if ( (activity[variable] += bump_value) > 1e100 ) {
            // Rescale:
            for (int i = 0; i < activity.size(); i++)
                activity[i] *= 1e-100;
            bump_value *= 1e-100;
        }

        // Update heap with respect to new activity:
        if (heap.inHeap(variable))
            heap.bubble_up(variable);
    }
};

#endif