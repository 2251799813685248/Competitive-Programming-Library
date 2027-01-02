#pragma once
#ifndef QUOTIENTS_HPP_
#define QUOTIENTS_HPP_

#include <list.hpp>
#include <array.hpp>
#include <cmath>
#include <algorithm>

namespace a1073741824{

using ll = long long;

/// @brief 1<=x<=M の範囲におけるN/xの商を列挙する。 {値, 左端, 右端(半開区間)}の形で求まる。
constexpr list<array<ll,3>> enumerate_quotient(ll N, ll M){
    list<array<ll,3>> ret;
    if (N == 0){
        ret.append({0,1,M});
        return ret;
    }
    ll k0 = std::sqrtl(N)-100;
    k0 = std::max(0ll, k0);
    ll k0r = std::sqrtl(N)+100;
    while (k0r*(k0r+1) <= N){
        k0r++;
    }
    while (k0r-k0 > 1){
        ll mid = (k0+k0r)/2;
        if (mid*(mid+1) <= N){
            k0 = mid;
        }
        else{
            k0r = mid;
        }
    }
    for (ll k = k0; k >= 0; k--){
        ret.append({k, N/(k+1)+1, std::min(M+1, k > 0 ? N/k+1 : M+1)});
        if (ret.back()[1] >= ret.back()[2]){
            ret.pop();
            break;
        }
    }
    std::reverse(ret.begin(), ret.end());
    for (ll x = std::min(M, N/(k0+1)); x >= 1; x--){
        ret.append({N/x, x,x+1});
    }
    return ret;
}

}

#endif /* QUOTIENTS_HPP_ */