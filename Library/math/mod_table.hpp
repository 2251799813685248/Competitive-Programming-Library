#pragma once
#ifndef INV_TABLE_HPP_
#define INV_TABLE_HPP_

#include <algorithm>
#include <list.hpp>
#include <cassert>
#include <modint.hpp>
#include <prime_and_divisors.hpp>

namespace a1073741824{

using uint = unsigned;
using ull = unsigned long long;
using ll = long long;


/// @brief mod M上での階乗,逆元テーブルを保持する構造体
/// @tparam M 
template<uint M>
class mod_table{
    using mint = constant_modint<M>;
    static_assert(MillerRabin<ull>(M));
    list<mint> invmodlist;
    list<mint> factorialmodlist;
    list<mint> factorialmodinvlist;
    uint N_MAX;

    public:
    constexpr mod_table(const uint N_MAX__){
        N_MAX = std::max(1u, N_MAX__);
        invmodlist = list<mint>(N_MAX+1);
        factorialmodlist = list<mint>(N_MAX+1);
        factorialmodinvlist = list<mint>(N_MAX+1);
        invmodlist[1] = 1;
        for (uint i = 2; i <= N_MAX; i++){
            invmodlist[i] = (M-M/i)*invmodlist[M%i];
        }
        factorialmodinvlist[0] = 1;
        factorialmodlist[0] = 1;
        for (ull i = 1; i <= N_MAX; i++){
            factorialmodinvlist[i] = invmodlist[i]*factorialmodinvlist[i-1];
            factorialmodlist[i] = factorialmodlist[i-1]*i;
        }
    }
    inline constexpr mint inv(ll x, mint default_value = 0) const {
        assert(x != 0 && x <= N_MAX);
        if (x < 0){return default_value;}
        return static_cast<mint>(invmodlist[x]);
    }
    inline constexpr mint fact(ll x, mint default_value = 0) const {
        assert(x <= N_MAX);
        if (x < 0){return default_value;}
        return static_cast<mint>(factorialmodlist[x]);
    }
    inline constexpr mint factinv(ll x, mint default_value = 0) const {
        assert(x <= N_MAX);
        if (x < 0){return default_value;}
        return static_cast<mint>(factorialmodinvlist[x]);
    }
    inline constexpr mint inv(mint x, mint default_value = 0) const {return inv(x.val, default_value);}
    inline constexpr mint fact(mint x, mint default_value = 0) const {return fact(x.val, default_value);}
    inline constexpr mint factinv(mint x, mint default_value = 0) const {return factinv(x.val, default_value);}
};

}

#endif /* INV_TABLE_HPP_ */