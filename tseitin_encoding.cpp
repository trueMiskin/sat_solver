#include "tseitin_encoding.hpp"
#include <vector>
#include <string>
#include <map>
#include <iostream>
#include <cctype>

using namespace std;


struct Node{
    string token;
    Node *left = nullptr, *right = nullptr;
    int variable_num = -1;

    Node(string& token){
        this->token = token;
    }

    void delete_nodes(){
        if (left){
            left->delete_nodes();
            delete left;
        }
        if (right){
            right->delete_nodes();
            delete right;
        }
    }

    void debug_print(ostream* output){
        *output << token;
        if (left){
            *output << "(";
            left->debug_print(output);
            *output << ")";
        }
        if (right){
            *output << "(";
            right->debug_print(output);
            *output << ")";
        }
    }
};

struct TseitinEncodingWorkingData{
    ClausesList clauses;
    map<string, int, map_cmp> var_map;
    int new_variable = 1;

    int get_new_variable(){
        return new_variable++;
    }

    int get_variable(Node* node){
        if (node->variable_num != -1){
            return node->variable_num;
        }

        string& token = node->token;
        if (token == "and" || token == "or" || token == "not"){
            node->variable_num = get_new_variable();
            return node->variable_num;
        }

        auto var = var_map.find(token);
        if (var == var_map.end()){
            node->variable_num = get_new_variable();
            var_map[token] = node->variable_num;
        }
        return var_map[token];
    }
};

Node* parse_input(istream* input){
    vector<Node*> nodes;
    string token = "";
    char c;
    while(input->get(c)){
        if (c == '('){
            nodes.push_back(parse_input(input));
        }else if (c == ')'){
            if (token != ""){
                Node* node = new Node(token);
                nodes.push_back(node);
            }

            if (nodes.size() == 0){
                cerr << "Error: Empty clause" << endl;
                exit(1);
            }

            Node* root = nodes[0];
            if (root->token == "not"){
                if (nodes.size() != 2){
                    cerr << "Error: Found more tokens for not clause" << endl;
                    exit(1);
                }
                root->left = nodes[1];
                return root;
            }

            if (root->token != "and" && root->token != "or"){
                cerr << "Error: Found unknown token: " << token << endl;
                exit(1);
            }

            if (nodes.size() != 3){
                cerr << "Error: invalid input" << endl;
                exit(1);
            }

            root->left = nodes[1];
            root->right = nodes[2];
            return root;
        }else if (isspace(c)){
            if (token != ""){
                Node* node = new Node(token);
                nodes.push_back(node);
                token = "";
            }
        }
        else{
            token += c;
        }
    }

    if (nodes.size() != 1){
        cerr << "Error: invalid input" << endl;
        exit(1);
    }
    return nodes[0];
}


void tseitin_encoding(Node* root, TseitinEncodingWorkingData& data,
        bool left_to_right){

    if (root->token == "and"){
        int clause_var = data.get_variable(root);
        int left_var = data.get_variable(root->left);
        int right_var = data.get_variable(root->right);
        // clause_var => left_var and right_var
        // (-clause_var or left_var) and (-clause_var or right_var)
        data.clauses.add_clause({-clause_var, left_var});
        data.clauses.add_clause({-clause_var, right_var});

        if (!left_to_right){
            // left_var and right_var => clause_var
            // -left_var or -right_var or clause_var
            data.clauses.add_clause({-left_var, -right_var, clause_var});
        }
        tseitin_encoding(root->left, data, left_to_right);
        tseitin_encoding(root->right, data, left_to_right);
    }else if (root->token == "or"){
        int clause_var = data.get_variable(root);
        int left_var = data.get_variable(root->left);
        int right_var = data.get_variable(root->right);
        // clause_var => left_var or right_var
        // -clause_var or left_var or right_var
        data.clauses.add_clause({-clause_var, left_var, right_var});

        if (!left_to_right){
            // left_var or right_var => clause_var
            // (-left_var and -right_var) or clause_var
            data.clauses.add_clause({-left_var, clause_var});
            data.clauses.add_clause({-right_var, clause_var});
        }
        tseitin_encoding(root->left, data, left_to_right);
        tseitin_encoding(root->right, data, left_to_right);
    }else if (root->token == "not"){
        int clause_var = data.get_variable(root);
        int left_var = data.get_variable(root->left);
        // clause_var => not left_var
        // -clause_var or -left_var
        data.clauses.add_clause({-clause_var, -left_var});

        if(!left_to_right){
            // not left_var => clause_var
            // left_var or clause_var
            data.clauses.add_clause({left_var, clause_var});
        }

        tseitin_encoding(root->left, data, left_to_right);
    }else{
        if (data.clauses.size() == 0){
            data.clauses.add_clause({data.get_variable(root)});
        }
    }
}

TseitinEncodingResult tseitin_encoding(istream* input, bool left_to_right){
    Node* root = parse_input(input);
    TseitinEncodingWorkingData data;
    tseitin_encoding(root, data, left_to_right);
    // root variable should be always true
    data.clauses.add_clause({data.get_variable(root)});
    root->delete_nodes();
    delete root;

    return {std::move(data.clauses), std::move(data.var_map), data.new_variable - 1};
}