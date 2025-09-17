#include<bits/stdc++.h>
#include "argparse.hpp"
#include "common.hpp"
#include "tseitin_encoding.hpp"

using namespace std;

int main(int argc, char* argv[]){
    argparse::ArgumentParser program("formula2cnf");
    program.add_description("Convert input file from simplified SMT-LIB format to CNF using Tseitin encoding");
    program.add_argument("input")
        .help("Input file")
        .default_value(string("-"));
    program.add_argument("output")
        .help("Output file")
        .default_value(string("-"));
    program.add_argument("--left-to-right")
        .help("Use left-to-right implications instead of equivalencies")
        .default_value(false)
        .implicit_value(true);

    try {
        program.parse_args(argc, argv);
    }
    catch (const exception& err) {
        cerr << err.what() << endl;
        cerr << program;
        exit(1);
    }

    string input_file = program.get<string>("input");
    string output_file = program.get<string>("output");
    bool left_to_right = program.get<bool>("--left-to-right");
    
    istream* input = &cin;
    ostream* output = &cout;
    if (program.is_used("input")){
        input = new ifstream(input_file);
        if (!input){
            cerr << "Error: cannot open file " << input_file << endl;
            return 1;
        }
    }

    if (program.is_used("output")){
        output = new ofstream(output_file);
    }

    auto [clauses, var_map, num_variables] = tseitin_encoding(input, left_to_right);
    // debug print - translation from old variable to new variable 
    for (auto& var : var_map){
        *output << "c " << var.first << " -> " << var.second << endl;
    }
    *output << "p cnf " << num_variables << " " << clauses.size() << endl;
    for (auto& clause : clauses.clauses){
        for (int var : clause->literals){
            *output << var << " ";
        }
        *output << "0" << endl;
    }

    // root->debug_print(output);
}