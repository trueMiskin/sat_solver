#ifndef RESTARTS_HPP
#define RESTARTS_HPP

#include <climits>

typedef unsigned long long int ull;

class Restart {
    public:
    virtual ull gen() = 0;
};

class NoRestart : public Restart {
    public:
    ull gen() override {
        return ULLONG_MAX;
    }
};

class GeometricRestart : public Restart {
    ull current;
    public:
    GeometricRestart() : GeometricRestart(64) {}
    GeometricRestart(ull init_value) : current(init_value) {}
    ull gen() override {
        ull result = current;
        current = current << 1;
        return result;
    }
};

class LubyRestart : public Restart {
    ull current = 1;
    ull luby_factor;
    public:
    LubyRestart() : LubyRestart(100) {}
    LubyRestart(ull luby_factor) : luby_factor(luby_factor) {}

    ull _luby(ull x){
        ull k = 1;
        while(true){
            if (x == (1 << k) - 1){
                return 1 << (k - 1);
            }else if ((1 << (k - 1)) <= x && x < (1 << k) - 1){
                return _luby(x - (1 << (k - 1)) + 1);
            }
            k++;
        }
    }

    ull gen() override {
        return luby_factor * _luby(current++);
    }
};

#endif