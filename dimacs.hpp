#ifndef DIMACS_HPP
#define DIMACS_HPP

#include "common.hpp"
#include <vector>
#include <iostream>
#include <sstream>

int load_dimacs(std::istream* input, ClausesList& clauses){
    std::string line;
    int number_of_variables;
    while(std::getline(*input, line)){
        if (line[0] == 'c'){
            continue;
        }
        if (line[0] == 'p'){
            std::istringstream iss(line);
            
            std::string token;
            iss >> token >> token;

            int number_of_clauses;
            iss >> number_of_variables >> number_of_clauses;
            clauses.clauses.reserve(number_of_clauses);
            continue;
        }

        std::istringstream iss(line);
        int literal;
        std::vector<int> clause;
        while(iss >> literal){
            if (literal == 0){
                break;
            }
            clause.push_back(literal);
        }

        if (literal != 0){
            std::cerr << "Error: Clause not terminated with 0" << std::endl;
            exit(1);
        }

        if (clause.empty()){
            continue;
        }
        clauses.add_clause(std::move(clause));
    }
    return number_of_variables;
}

#endif