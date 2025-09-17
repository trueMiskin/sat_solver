#ifndef TSEITIN_ENCODING_HPP
#define TSEITIN_ENCODING_HPP

#include "common.hpp"
#include <map>
#include <tuple>
#include <string>

struct map_cmp{
    bool operator()(const std::string& a, const std::string& b) const{
        return std::stoi(a.substr(1)) < std::stoi(b.substr(1));
    }
};

struct TseitinEncodingResult{
    ClausesList clauses;
    std::map<std::string, int, map_cmp> var_map;
    int num_variables;
};

TseitinEncodingResult tseitin_encoding(std::istream* input, bool left_to_right);

#endif