#pragma once
#ifndef CRT_HPP_
#define CRT_HPP_


#include <iterator>
#include <numeric>
#include <error_output.hpp>
#include <array.hpp>
#include <cmath>
#include <list.hpp>
#include <math_functions.hpp>

namespace a1073741824{

using ll = long long;
using ld = long double;
using ull = unsigned long long;
#ifdef BOOST_VERSION
using bll = boost::multiprecision::cpp_int;
#endif
#ifndef CPL_LEN_DEFINED
#define CPL_LEN_DEFINED
template<typename T> inline constexpr ll len(const T& A){return std::ssize(A);}
#endif

// Garnerのアルゴリズムで元の数を復元する。すべての法同士が互いに素である必要がある。解のうち最小の非負整数が返る。
template<typename T> constexpr T crt_relatively_prime(const list<T>& r, const list<T>& m){
    T ans = 0;
    int N = len(r);
#ifdef DEBUG_a1073741824
    if (N != len(m)){log_error("ValueError: len(r) must be equal len(m)");}
#endif
    list<T> A(N);
    for (int i = 0; i < N; i++){
        T b = r[i]%m[i];
        T cumulative_prod = 1;
        for (int k = 0; k < i; k++){
            b += m[i]-cumulative_prod%m[i]*A[k]%m[i];
            if (b >= m[i]){b -= m[i];}
            cumulative_prod *= m[k];
        }
        A[i] = b*inverse_mod<T>(cumulative_prod, m[i])%m[i];
        ans += A[i]*cumulative_prod;
    }
    return ans;
}

// Garnerのアルゴリズムで元の数を復元する。すべての法同士が互いに素である必要がある。解のうち最小の非負整数%MODが返る。
template<typename T> constexpr T crt_relatively_prime(const list<T>& r, const list<T>& m, T MOD){
    T ans = 0;
    int N = len(r);
#ifdef DEBUG_a1073741824
    if (N != len(m)){log_error("ValueError: len(r) must be equal len(m)");}
#endif
    list<T> A(N);
    for (int i = 0; i < N; i++){
        T b = r[i]%m[i];
        T cumulative_prod1 = 1;
        T cumulative_prod2 = 1;
        for (int k = 0; k < i; k++){
            b += m[i]-cumulative_prod1*A[k]%m[i];
            if (b >= m[i]){b -= m[i];}
            cumulative_prod1 = cumulative_prod1*m[k]%m[i];
            cumulative_prod2 = cumulative_prod2*m[k]%MOD;
        }
        A[i] = b*inverse_mod<T>(cumulative_prod1, m[i])%m[i];
        ans += A[i]*cumulative_prod2%MOD;
        if (ans >= MOD){
            ans -= MOD;
        }
    }
    return ans;
}

template<typename T> inline constexpr T internal_arrange_mod(T m1, T m2, T g){
    using std::gcd;
    g = gcd(g, m2/g);
    T temp = m1;
    do{
        temp /= g;
        g = gcd(g, temp);
    }while(g > 1);
    return temp;
}

// Garnerのアルゴリズムで元の数を復元する。存在しなければ-1が返り、存在するならばありうるもののうち、最小の非負整数が返る。
//modの最小公倍数も求まる。
template<typename T> constexpr array<T, 2> crt(list<T> r, list<T> m){
    using std::gcd;
    int N = len(r);
#ifdef DEBUG_a1073741824
    if (N != len(m)){log_error("ValueError: len(r) must be equal len(m)");}
#endif
    for (int i = 0; i < N-1; i++){
        for (int j = i+1; j < N; j++){
            T g = gcd(m[i], m[j]);
            if ((r[i]-r[j])%g){
                return {-1, -1};
            }
            m[i] = internal_arrange_mod(m[i], m[j], g);
            m[j] /= gcd(m[i], g);
        }
    }
    T prod = 1;
    for (int i = 0; i < N; i++){
        r[i] %= m[i];
        prod *= m[i];
    }
    return {crt_relatively_prime<T>(r, m), prod};
}
// Garnerのアルゴリズムで元の数を復元する。存在しなければ-1が返り、存在するならばありうるもののうち、最小の非負整数%MODが返る。
//modの最小公倍数も求まる。
template<typename T> constexpr array<T, 2> crt(list<T> r, list<T> m, T MOD){
    using std::gcd;
    int N = len(r);
#ifdef DEBUG_a1073741824
    if (N != len(m)){log_error("ValueError: len(r) must be equal len(m)");}
#endif
    for (int i = 0; i < N-1; i++){
        for (int j = i+1; j < N; j++){
            T g = gcd(m[i], m[j]);
            if ((r[i]-r[j])%g){
                return {-1, -1};
            }
            m[i] = internal_arrange_mod(m[i], m[j], g);
            m[j] /= gcd(m[i], g);
        }
    }
    T prod = 1;
    for (int i = 0; i < N; i++){
        r[i] %= m[i];
        prod = prod*m[i]%MOD;
    }
    return {crt_relatively_prime<T>(r, m, MOD), prod};
}

}

#endif /* CRT_HPP_ */
