#pragma once
#ifndef RANDINT__HPP_
#define RANDINT__HPP_

#include <random>
#include <cassert>

namespace a1073741824{

using ll = long long;
using ull = unsigned long long;


/// @brief 符号付き64bit整数の範囲内の乱数を生成する。
struct randint{
    std::mt19937_64 mt;
    std::uniform_int_distribution<ull> ui;
    randint(ll seed = 9223372036854775807ll){
        if (seed == 9223372036854775807ll){
            std::random_device rd;
            mt = std::mt19937_64(rd());
        }
        else{
            mt = std::mt19937_64(seed);
        }
        ui = std::uniform_int_distribution<ull>(0, 18446744073709551615ull);
    };
    /// @brief `L`以上`R`未満の乱数を生成する。
    /// @param L
    /// @param R
    ll gen(ll L = -9223372036854775807ll, ll R = 9223372036854775807ll){
        assert(L<R);
        ull M = R-L;
        return ui(mt)%M+L;
    }
};

}

#endif /* RANDINT__HPP_ */