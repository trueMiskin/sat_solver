#include <bits/stdc++.h>
#include "argparse.hpp"
#include "common.hpp"
#include "dimacs.hpp"
#include "tseitin_encoding.hpp"
#include "unit_propagation.hpp"
#include "clause_learning.hpp"
#include "restarts.hpp"
#include "variable_heuristics.hpp"

using namespace std;

struct IncreaseLevelGuard{
    Assigment& assigment;
    IncreaseLevelGuard(Assigment& assigment) : assigment(assigment){
        assigment.increase_decision_level();
    }

    ~IncreaseLevelGuard(){
        assigment.decrease_decision_level();
    }
};

constexpr int SOLUTION_FOUND = -100;
constexpr int RESTART = -200;

class Solver {
    public:
    ClausesList& clauses;
    Assigment& assigment;
    Restart* restart;
    ClauseLearning* clause_learning;
    VariableHeuristics* variable_heuristics;
    
    double cla_inc = 1;              // Amount to bump next clause with.
    vector<double> activity;         // A heuristic measurement of the activity of a variable.
    size_t db_size;                  // Actual size of cached clauses.
    size_t increase_db_size;         // Increase DB size by this value.
    bool delete_learned_clauses;     // Delete learned clauses when cache is full?

    unsigned long long int next_restart;
    unsigned long long int actual_conflicts = 0;

    Solver(ClausesList& clauses, Assigment& assigment, Restart* restart,
        ClauseLearning* clause_learning, size_t db_size, size_t increase_db_size,
        bool delete_learned_clauses, VariableHeuristics* variable_heuristics) :
        clauses(clauses),
        assigment(assigment),
        restart(restart),
        clause_learning(clause_learning),
        db_size(db_size), increase_db_size(increase_db_size),
        delete_learned_clauses(delete_learned_clauses),
        variable_heuristics(variable_heuristics) {}
    
    bool solve(){
        bool increase_limits = false;
        Backtrack result = {RESTART, false};

        clauses.initial_clause_number = clauses.size();
        while(result.backtrack_to == RESTART
                // Special case for learned single variable clause
                // with assertion level 0 (+1)
                || result.backtrack_to == 1){
            // rollback all assignments until first decision
            assigment.rollback(1, variable_heuristics);
            for(int i = 0; i < clauses.size(); i++){
                if(clauses.is_deleted[i])
                    continue;

                assigment.unit_propagation->add_clause_to_proccess(clauses[i]);
            }
            variable_heuristics->insert_all_variables();

            actual_conflicts = 0;
            next_restart = restart->gen();
            result = dpll();
        }
        return result.backtrack_to == SOLUTION_FOUND;
    }

    private:
    void increase_clause_activity (Clause* c) {
        if ( (c->activity += cla_inc) > 1e20 ) {
            // Rescale:
            for (int i = clauses.initial_clause_number; i < clauses.size(); i++)
                clauses[i]->activity *= 1e-20;
            cla_inc *= 1e-20;
        }
    }

    // Sort function from glucose
    struct ReduceDB_lt { 
        bool operator () (const Clause* x, const Clause* y) {
            if (x->literals.size() > 2 && y->literals.size() == 2) return 1;

            if (y->literals.size() > 2 && x->literals.size() == 2) return 0;
            if (x->literals.size() == 2 && y->literals.size() == 2) return 0;

            return x->activity < y->activity;
        }
    };

    void reduce_db(){
        vector<Clause*> learnts;
        for(int i = clauses.initial_clause_number; i < clauses.size(); i++){
            learnts.push_back(clauses[i]);
        }
        double  extra_lim = cla_inc / (learnts.size());

        sort(learnts.begin(), learnts.end(), ReduceDB_lt());

        for(int i = 0; i < learnts.size(); i++){
            Clause* c = learnts[i];
            if (c->literals.size() > 2 && (i < learnts.size() / 2 || c->activity < extra_lim)){
                clauses.delete_clause(c->clause_id);
                assigment.unit_propagation->delete_clause(c);
                assigment.statistics.deleted_clauses++;
            }
        }
    }

    // DPLL algorithm
    // Returns number -> go back to given decision level
    Backtrack dpll(){
        Clause* conflict = assigment.unit_propagation->propagate(clauses, assigment);
        if (conflict != nullptr){
            if (assigment.decision_level == 0)
                // unsatisfiable
                return {-1, false};

            increase_clause_activity(conflict);
            variable_heuristics->increase_var_activity(conflict);
            variable_heuristics->var_decay_bump();

            if (delete_learned_clauses && clauses.deleted_clauses.empty()
                    && clauses.size() - clauses.initial_clause_number >= db_size){
                reduce_db();
                db_size += increase_db_size;
            }

            Backtrack backtrack_info = clause_learning->learn(conflict, assigment, clauses);
            actual_conflicts++;
            if (actual_conflicts == next_restart){
                return {RESTART, false};
            }
            return backtrack_info;
        }

        // on return is automatically decreased decision level
        IncreaseLevelGuard guard(assigment);

        int unassigned_variable = variable_heuristics->get_next(assigment);
        if (unassigned_variable == NO_VARIABLE)
            return {SOLUTION_FOUND, false};

        assigment.statistics.decisions++;

        Backtrack result = {assigment.decision_level + 1, false};
        while(assigment.decision_level < result.backtrack_to){
            assigment.rollback(assigment.decision_level, variable_heuristics);
            assigment.assign(unassigned_variable, 0, nullptr);
            result = dpll();
            if(result.backtrack_to == SOLUTION_FOUND)
                return result;
        }
        if(assigment.decision_level > result.backtrack_to
                || (result.backtrack_to == assigment.decision_level
                    && result.immediate_return
                ))
            return result;

        result = {assigment.decision_level + 1, false};

        while(assigment.decision_level < result.backtrack_to){
            assigment.rollback(assigment.decision_level, variable_heuristics);
            assigment.assign(unassigned_variable, 1, nullptr);
            result = dpll();
            if(result.backtrack_to == SOLUTION_FOUND)
                return result;
        }

        // I don't need to rollback here, because
        // I will rollback at higher level
        // assigment.rollback(assigment.decision_level);

        if (result.backtrack_to == assigment.decision_level && !result.immediate_return)
            result.backtrack_to--;
        // when variable is unsatisfiable -> backtrack
        return result;
    }
};

enum class UnitPropagationType {
    AdjacencyList,
    WatchedLiterals
};

enum class ClauseLearningType {
    NoLearning,
    FirstUIP
};

enum class RestartType {
    NoRestart,
    Geometric,
    Luby
};

enum class VariableHeuristicType {
    Sequential,
    StaticJeroslowWang,
    VSIDS
};

int main(int argc, char* argv[]){
    string input_file;
    bool smt_lib_format = false;
    argparse::ArgumentParser program("SAT Solver");
    program.add_argument("input")
        .help("Input file")
        .default_value(string("-"))
        .store_into(input_file);
    
    program.add_argument("-s", "--smt-lib")
        .help("Use SMT-LIB format (*.sat file) instead of DIMACS (*.cnf file)")
        .flag()
        .store_into(smt_lib_format);

    UnitPropagationType unit_propagation_type = UnitPropagationType::WatchedLiterals;
    auto& unit_prop_group = program.add_mutually_exclusive_group();
    unit_prop_group.add_argument("--adj", "--adjacency_list")
        .action([&](const auto &){unit_propagation_type = UnitPropagationType::AdjacencyList;})
        .help("Use adjacency list unit propagation")
        .flag();
    unit_prop_group.add_argument("--watch", "--watched_literals")
        .action([&](const auto &){unit_propagation_type = UnitPropagationType::WatchedLiterals;})
        .help("Use watched literals unit propagation (default)")
        .flag();
    
    ClauseLearningType clause_learning_type = ClauseLearningType::FirstUIP;
    auto& clause_learning_group = program.add_mutually_exclusive_group();
    clause_learning_group.add_argument("--no-learning")
        .action([&](const auto &){clause_learning_type = ClauseLearningType::NoLearning;})
        .help("Do not use learning during conflict resolution")
        .flag();
    clause_learning_group.add_argument("--first-uip")
        .action([&](const auto &){clause_learning_type = ClauseLearningType::FirstUIP;})
        .help("Use FirstUIP learning during conflict resolution + backjumping (default)")
        .flag();

    RestartType restart_type = RestartType::Geometric;
    auto& restart_group = program.add_mutually_exclusive_group();
    restart_group.add_argument("--no-restart")
        .action([&](const auto &){restart_type = RestartType::NoRestart;})
        .help("Do not use restarts")
        .flag();
    restart_group.add_argument("--geometric")
        .action([&](const auto &){restart_type = RestartType::Geometric;})
        .help("Use geometric restarts (default)")
        .flag();
    restart_group.add_argument("--luby")
        .action([&](const auto &){restart_type = RestartType::Luby;})
        .help("Use Luby restarts")
        .flag();

    size_t lbd_limit;
    program.add_argument("--lbd")
        .help("LBD limit for clause deletion")
        .default_value((size_t)6)
        .scan<'u', size_t>()
        .store_into(lbd_limit);
    size_t short_clause_limit;
    program.add_argument("--short", "--short-clause")
        .help("Short clause limit for clause deletion")
        .default_value((size_t)30)
        .scan<'u', size_t>()
        .store_into(short_clause_limit);
    
    size_t init_db_size;
    program.add_argument("--db", "--db-size")
        .help("Initial size of learned clauses database")
        .default_value((size_t)2000)
        .scan<'u', size_t>()
        .store_into(init_db_size);
    size_t increase_db_size;
    program.add_argument("--db-inc", "--db-increase")
        .help("Increase DB size by this value")
        .default_value((size_t)300)
        .scan<'u', size_t>()
        .store_into(increase_db_size);
    
    bool delete_learned_clauses = true;
    auto& delete_group = program.add_mutually_exclusive_group();
    delete_group.add_argument("--no-delete")
        .help("Do not delete learned clauses at all")
        .flag()
        .action([&](const auto &){delete_learned_clauses = false;});
    delete_group.add_argument("--delete")
        .help("Delete learned clauses when cache is full (default)")
        .flag()
        .action([&](const auto &){delete_learned_clauses = true;});
    
    VariableHeuristicType variable_heuristic_type = VariableHeuristicType::VSIDS;
    auto& variable_heuristic_group = program.add_mutually_exclusive_group();
    variable_heuristic_group.add_argument("--seq", "--sequential")
        .action([&](const auto &){variable_heuristic_type = VariableHeuristicType::Sequential;})
        .help("Use sequential variable heuristic")
        .flag();
    variable_heuristic_group.add_argument("--jw", "--jeroslow-wang")
        .action([&](const auto &){variable_heuristic_type = VariableHeuristicType::StaticJeroslowWang;})
        .help("Use static Jeroslow-Wang variable heuristic")
        .flag();
    variable_heuristic_group.add_argument("--vsids")
        .action([&](const auto &){variable_heuristic_type = VariableHeuristicType::VSIDS;})
        .help("Use VSIDS variable heuristic (default)")
        .flag();
    
    double vsids_bump_decay;
    program.add_argument("--bump-decay")
        .help("Bump decay for VSIDS heuristic")
        .default_value(0.95)
        .scan<'f', double>()
        .store_into(vsids_bump_decay);

    bool csv = false;
    program.add_argument("--csv")
        .help("Print statistics in CSV format")
        .flag()
        .action([&](const auto &){csv = true;});

    bool minimal = false;
    program.add_argument("--minimal")
        .help("Print minimal output")
        .flag()
        .action([&](const auto &){minimal = true;});
    
    try {
        program.parse_args(argc, argv);
    }
    catch (const exception& err) {
        cerr << err.what() << endl;
        cerr << program;
        exit(1);
    }

    istream* input = &cin;
    if (program.is_used("input")){
        input = new ifstream(input_file);
        if (!input){
            cerr << "Error: cannot open file " << input_file << endl;
            return 1;
        }
    }

    ClausesList clauses;
    map<string, int, map_cmp> var_map;
    int number_of_variables;
    if (!smt_lib_format){
        number_of_variables = load_dimacs(input, clauses);
    }else{
        auto result = tseitin_encoding(input, false);
        clauses = move(result.clauses);
        var_map = move(result.var_map);
        number_of_variables = result.num_variables;
    }

    UnitPropagation* unit_propagation;
    switch(unit_propagation_type){
        case UnitPropagationType::AdjacencyList:
            unit_propagation = new AdjacencyListPropagation(clauses, number_of_variables);
            break;
        case UnitPropagationType::WatchedLiterals:
            unit_propagation = new WatchLiteralsPropagation(clauses, number_of_variables);
            break;
    }

    ClauseLearning* clause_learning;
    switch(clause_learning_type){
        case ClauseLearningType::NoLearning:
            clause_learning = new NoLearning();
            break;
        case ClauseLearningType::FirstUIP:
            clause_learning = new FirstUIP(lbd_limit, short_clause_limit);
            break;
    }

    Restart* restart;
    switch(restart_type){
        case RestartType::NoRestart:
            restart = new NoRestart();
            break;
        case RestartType::Geometric:
            restart = new GeometricRestart();
            break;
        case RestartType::Luby:
            restart = new LubyRestart();
            break;
    }

    VariableHeuristics* variable_heuristics;
    switch(variable_heuristic_type){
        case VariableHeuristicType::Sequential:
            variable_heuristics = new SequentialVariableHeuristics(number_of_variables);
            break;
        case VariableHeuristicType::StaticJeroslowWang:
            variable_heuristics = new StaticJeroslowWang(number_of_variables, clauses);
            break;
        case VariableHeuristicType::VSIDS:
            variable_heuristics = new VSIDS(number_of_variables, vsids_bump_decay);
            break;
    }

    Statistics stats;
    Assigment assigment(number_of_variables, unit_propagation, stats
    );
    stats.start_timer();
    bool result = Solver(clauses, assigment, restart, clause_learning,
        init_db_size, increase_db_size, delete_learned_clauses,
        variable_heuristics
    ).solve();

    stats.end_timer();

    if (minimal){
        cout << (result ? "SAT" : "UNSAT") << endl;
        return 0;
    }

    if (csv){
        cout << stats.decisions << "," << stats.propagations << "," << stats.learned_clauses << "," << stats.deleted_clauses << "," << chrono::duration_cast<chrono::milliseconds>(stats.end - stats.start).count() << endl;
        return 0;
    }

    cout << "Decisions: " << stats.decisions << endl;
    cout << "Propagations: " << stats.propagations << endl;
    cout << "Learned clauses: " << stats.learned_clauses << endl;
    cout << "Deleted clauses: " << stats.deleted_clauses << endl;
    cout << "Time: " << chrono::duration_cast<chrono::milliseconds>(stats.end - stats.start).count() << "ms" << endl;
    if (result){
        cout << "SAT" << endl;
        if (smt_lib_format){
            for (auto [variable_name, cnf_variable] : var_map){
                cout << assigment[cnf_variable] << " ";
            }
            cout << endl;
        }else{
            for (int i = 1; i < assigment.size(); i++){
                cout << (assigment[i] == 1 ? i : -i) << " ";
            }
            cout << endl;
        }
    }else{
        cout << "UNSAT" << endl;
    }
}