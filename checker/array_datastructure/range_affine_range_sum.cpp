// https://github.com/2251799813685248/Competitive-Programming-Library

#include <deque>
#include <iostream>
#include <iterator>
#include <ranges>
#include <cmath>
#include <set>
#include <utility>
#include <string>
#include <unordered_map>
#include <vector>
#include <list.hpp>
#include <algorithm>
#include <iostream>
#include <cassert>
#include <functional>
#include <utility>
#include <chrono>
#include <format>
#include <iomanip>
#include <immintrin.h>

// #include <boost/multiprecision/cpp_int.hpp>


using namespace std;
using ll = long long;
using lll = __int128_t;
using ull = unsigned long long;
#ifdef BOOST_VERSION
using bll = boost::multiprecision::cpp_int;
#endif
using ld = long double;
using pii = array<int,2>;
using pll = array<ll,2>;
using plll = array<lll,2>;
using tll = array<ll,3>;

#define vall(A) A.begin(), A.end()
template<typename T> inline bool btest(T K, int i){return K&(1ull<<i);}
#ifndef LEN_DEFINED
#define LEN_DEFINED
template<typename T> inline constexpr ll len(const T& A){return ssize(A);}
#endif
constexpr ll pow2ll[63] = {1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768,65536,131072,262144,524288,1048576,2097152,4194304,8388608,16777216,33554432,67108864,134217728,268435456,536870912,1073741824,2147483648,4294967296,8589934592,17179869184,34359738368,68719476736,137438953472,274877906944,549755813888,1099511627776,2199023255552,4398046511104,8796093022208,17592186044416,35184372088832,70368744177664,140737488355328,281474976710656,562949953421312,1125899906842624,2251799813685248,4503599627370496,9007199254740992,18014398509481984,36028797018963968,72057594037927936,144115188075855872,288230376151711744,576460752303423488,1152921504606846976,2305843009213693952,4611686018427387904};
constexpr ll pow10ll[19] = {1,10,100,1000,10000,100000,1000000,10000000,100000000,1000000000,10000000000,100000000000,1000000000000,10000000000000,100000000000000,1000000000000000,10000000000000000,100000000000000000,1000000000000000000};
constexpr ll di[4] = {0,1,0,-1};
constexpr ll di8[8] = {0,1,1,1,0,-1,-1,-1};
constexpr ll dj[4] = {1,0,-1,0};
constexpr ll dj8[8] = {1,1,0,-1,-1,-1,0,1};

constexpr ll mod = 998244353;

#include <fastio.hpp>
#include <modint.hpp>

using mint = constant_modint<mod>;



fastio::FastInput in;
fastio::FastOutput out;
#define cin do_not_use_cin

template<class... T> bool read(T&... values) { return in.read(values...); }
template<class... T> bool write(const T&... values) { return out.write(values...); }
template<class... T> bool print(const T&... values) { return out.print(values...); }
template<class... T> bool printflush(const T&... values) { return out.print(values...) && out.flush(); }
inline bool flush() { return out.flush(); }


#include <SegTree_Lazy.hpp>


using S = array<mint ,2>;
using F = array<mint ,2>;

S op(const S& a, const S& b){
    return {a[0]+b[0], a[1]+b[1]};
}
S m(const F& f, const S& a){
    return {a[0], f[0]*a[1]+f[1]*a[0]};
}
F c(const F& f, const F& g){
    return {f[0]*g[0], g[1]*f[0]+f[1]};
}

void solve(){
    
    int N,Q;
    in >> N >> Q;
    list<S> A(N);
    for (int i = 0; i < N; i++){
        in >> A[i][1];
        A[i][0] = 1;
    }
    LazySegTree<S,F,{0,0},op,m,c,{1,0}> T(A);
    for (int i = 0; i < Q; i++){
        int q;
        in >> q;
        if (q){
            int l,r;
            in >> l >> r;
            print(T.range_get(l, r)[1]);
        }
        else{
            int l,r;
            uint b,c;
            in >> l >> r >> b >> c;
            T.range_update(l, r, {b,c});
        }
    }

}


int main(){

    ll T = 1;
    // in >> T;
    while (T--){
        solve();
    }

}