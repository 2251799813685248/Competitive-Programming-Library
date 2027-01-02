#pragma once
#ifndef ROLLING_HASH_HPP_
#define ROLLING_HASH_HPP_

#include <algorithm>
#include <cstddef>
#include <string2.hpp>
#include <error_output.hpp>
#include <list.hpp>
#include <array.hpp>
#include <random>
#include <math_functions.hpp>

namespace a1073741824{

using ll = long long;
using pll = array<ll, 2>;


/// @brief ローリングハッシュの作成、接続など
struct rolling_hash{
    inline constexpr ull multiply_mod(ull x, ull y){
        ull a = x>>31, b = x&2147483647ull, c = y>>31, d = y&2147483647ull;
        ull mid1 = a*d+b*c;
        ull mid2 = mid1&1073741823ull;
        mid1 >>= 30;
        ull ret = 2*a*c+mid1+(mid2<<31)+b*d;
        ret = (ret>>61)+(ret&2305843009213693951ull);
        return ret < 2305843009213693951ull ? ret : ret-2305843009213693951ull;
    }
    std::random_device rd;
    std::uniform_int_distribution<int> ui1;
    std::uniform_int_distribution<int> ui2;
    ull B = 0;
    ull Binv;
    ull* powBull;
    ull* powBinvull;
    /// @brief ローリングハッシュライブラリを初期化
    rolling_hash(ull MAX_LEN){
        MAX_LEN = std::max(MAX_LEN, 1ull);
#ifdef DEBUG_a1073741824
        if (MAX_LEN > 2147483647){log_error("ValueError: Too large or negative size");}
#endif
        std::mt19937 gen(rd());
        ui1 = std::uniform_int_distribution<int>(134217728, 2147483647);
        ui2 = std::uniform_int_distribution<int>(1, 2147483647);
        //Bを設定
        while (B % 2305843009213693951ull == 0){
            B = (((ull)ui1(gen))<<31) + ui2(gen);
        }
        B %= 2305843009213693951ull;
        Binv = (2305843009213693951+(axby1<__int128_t>(B,2305843009213693951)[0])%2305843009213693951)%(__int128_t)2305843009213693951;
        powBull = new ull[MAX_LEN];
        powBinvull = new ull[MAX_LEN];
        powBull[0] = 1;
        powBinvull[0] = 1;
        for (int i = 1; i < MAX_LEN; i++){
            powBull[i] = multiply_mod(powBull[i-1],B);
            powBinvull[i] = multiply_mod(powBinvull[i-1], Binv);
        }
    }
    inline ull char_to_digit(char c){
        return (141*((3*c)^0b0101001101))^0b10010101110;
    }
    /// @brief 文字列Sにおいて、indexが0以上i以下の部分文字列のローリングハッシュを生成する。
    /// @param S 
    /// @return ローリングハッシュを記録した配列
    list<ull> gen_hash(const string2 &S){
        list<ull> r(S.size());
        r[0] = char_to_digit(S[0]);
        ull temp = B;
        for (std::size_t i = 1; i < S.size(); i++){
            r[i] = r[i-1] + multiply_mod(temp, char_to_digit(S[i]));
            if (r[i] >= 2305843009213693951ull){
                r[i] -= 2305843009213693951ull;
            }
            temp = multiply_mod(temp, B);
        }
        return r;
    }
    /// @brief indexが`l`以上`r`未満の部分文字列のハッシュを生成する。
    /// @param l 
    /// @param r 
    /// @return `[l,r)`のハッシュ
    ull get_hash(const list<ull> &hs, int l, int r){
        ull ret = 2305843009213693951ull + (r == 0 ? 0ull : hs[r-1]) - (l == 0 ? 0ull : hs[l-1]);
        if (ret >= 2305843009213693951ull){
            ret -= 2305843009213693951ull;
        }
        ret = multiply_mod(ret, powBinvull[l]);
        return ret;
    }
    /// @brief aのハッシュ、aの長さ、bのハッシュを用いてa+bのハッシュを生成する。
    /// @param a 
    /// @param len_a 
    /// @param b 
    /// @return 
    ull connect_hash(const ull a, const int len_a, const ull b){
        ull ret = a+multiply_mod(b, powBull[len_a]);
        if (ret >= 2305843009213693951ull){
            ret -= 2305843009213693951ull;
        }
        return ret;
    }
};

}

#endif /* ROLLING_HASH_HPP_ */
