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

/// @brief 複数の長方形の和集合の面積を求める。
/// @param rectangles `{l,r,d,u}` で長方形領域 `{(x,y) | l <= x <= r ∧ d <= y <= u}` を指定する。
ll area_of_union_of_rectangles(const list<array<int, 4>>& rectangles){
    if (rectangles.empty()) return 0;
    const int N = rectangles.size();
    struct XEndpoint {
        int x, index;
    };
    struct Event {
        int y, l, r, delta;
    };

    list<array<int,2>> Z;
    vector<Event> events;
    ll total_width;
    {
        vector<XEndpoint> endpoints;
        endpoints.reserve(2*N);
        for (int i = 0; i < N; ++i){
            const auto& rectangle = rectangles[i];
            endpoints.push_back({rectangle[0], 2*i});
            endpoints.push_back({rectangle[1], 2*i+1});
        }
        std::ranges::sort(endpoints, {}, &XEndpoint::x);

        Z.reserve(2*N-1);
        vector<int> rank(2*N);
        int previous_x = endpoints.front().x;
        total_width = ll(endpoints.back().x)-previous_x;
        for (auto [x, index] : endpoints){
            if (x != previous_x){
                Z.append({0, x-previous_x});
                previous_x = x;
            }
            rank[index] = Z.size();
        }

        events.reserve(2*N);
        for (int i = 0; i < N; ++i){
            const auto& rectangle = rectangles[i];
            const int l = rank[2*i];
            const int r = rank[2*i+1];
            events.push_back({rectangle[2], l, r, 1});
            events.push_back({rectangle[3], l, r, -1});
        }
    }
    std::ranges::sort(events, {}, &Event::y);

    LazySegTree<array<int,2>, int, {2147483647,0}, [](const array<int,2>& a, const array<int,2>& b){if (a[0] == b[0]){return array<int,2>{a[0], a[1]+b[1]};} return min(a,b);}, [](const int f, const array<int,2>& a){return array<int,2>{a[0]+f, a[1]};}, [](const int f, const int g){return g+f;}, 0> LST(Z);

    ll ans = 0;
    ll previous_y = events.front().y;
    for (auto [y, l, r, delta] : events){
        if (y != previous_y){
            auto [min_cover, min_width] = LST.get_all();
            ans += (y-previous_y)*(total_width-(min_cover == 0 ? min_width : 0));
            previous_y = y;
        }
        LST.range_update(l, r, delta);
    }
    return ans;
}


void solve(){
    int N;
    in >> N;
    list<array<int,4>> rect;
    rect.reserve(N);
    for (int i = 0; i < N; i++){
        int l,r,d,u;
        in >> l >> d >> r >> u;
        rect.append({l,r,d,u});
    }
    print(area_of_union_of_rectangles(rect));
}


int main(){

    ll T = 1;
    // in >> T;
    while (T--){
        solve();
    }

}
