#pragma once
#ifndef GENERAL__algorithm_sum_HPP_
#define GENERAL__algorithm_sum_HPP_

#include <algorithm>
#include <concepts>
#include <utility>
#include <immintrin.h>
#include <type_traits>
#include <limits>


namespace a1073741824{

using ll = long long;

template<class T> inline constexpr T max(T val){return val;}
template<class T, class... U> inline constexpr T max(T val1, U... val2){
    T temp = max(std::common_type_t<U...>(val2...));
    return val1 < temp ? temp : val1;
}
template<class T> inline constexpr T min(T val){return val;}
template<class T, class... U> inline constexpr T min(T val1, U... val2){
    T temp = max(std::common_type_t<U...>(val2...));
    return val1 < temp ? temp : val1;
}

template<typename T> concept has_compare_operator = requires (T a, T b){a < b;};
template<typename T, auto f> concept valid_compare_function = requires (T a, T b){static_cast<bool>(f(a,b));};
template<typename T> inline constexpr void quick_sort(T* A, int n) requires has_compare_operator<T>;
template<typename T> inline constexpr void insertion_sort(T* A, int n) requires has_compare_operator<T>;

namespace hybrid_sort {
namespace detail {
#pragma GCC push_options
#pragma GCC target("avx512f,popcnt")

template<class T> struct simd {
    static constexpr bool I32=sizeof(T)==4;
    static constexpr int L=64/sizeof(T);
    using M=std::conditional_t<I32,__mmask16,__mmask8>;
    static constexpr bool Signed = std::is_signed_v<T>;
    static __m512i lo(__m512i a, __m512i b) {
        if constexpr (I32 && Signed) return _mm512_min_epi32(a, b);
        else if constexpr (I32) return _mm512_min_epu32(a, b);
        else if constexpr (Signed) return _mm512_min_epi64(a, b);
        else return _mm512_min_epu64(a, b);
    }
    static __m512i hi(__m512i a, __m512i b) {
        if constexpr (I32 && Signed) return _mm512_max_epi32(a, b);
        else if constexpr (I32) return _mm512_max_epu32(a, b);
        else if constexpr (Signed) return _mm512_max_epi64(a, b);
        else return _mm512_max_epu64(a, b);
    }
    template<bool Strict>
    static M compare(__m512i a, __m512i b) {
        constexpr int op = Strict ? _MM_CMPINT_LT : _MM_CMPINT_LE;
        if constexpr (I32 && Signed) return _mm512_cmp_epi32_mask(a, b, op);
        else if constexpr (I32) return _mm512_cmp_epu32_mask(a, b, op);
        else if constexpr (Signed) return _mm512_cmp_epi64_mask(a, b, op);
        else return _mm512_cmp_epu64_mask(a, b, op);
    }
    static __m512i splat(T x) {
        if constexpr(I32) return _mm512_set1_epi32(x);
        else return _mm512_set1_epi64(x);
    }
    static __m512i blend(M m,__m512i a,__m512i b) {
        if constexpr(I32) return _mm512_mask_blend_epi32(m,a,b);
        else return _mm512_mask_blend_epi64(m,a,b);
    }
    static M mask(unsigned n) { return M((1u<<n)-1u); }
    static __m512i load(const T* p,M m,__m512i pad) {
        if constexpr(I32) return _mm512_mask_loadu_epi32(pad,m,p);
        else return _mm512_mask_loadu_epi64(pad,m,p);
    }
    static void store(T* p,M m,__m512i v) {
        if constexpr(I32) _mm512_mask_storeu_epi32(p,m,v);
        else _mm512_mask_storeu_epi64(p,m,v);
    }
    static void compress(T* p,M m,__m512i v) {
        if constexpr(I32) _mm512_mask_compressstoreu_epi32(p,m,v);
        else _mm512_mask_compressstoreu_epi64(p,m,v);
    }
    // Permute lane i to i XOR J.
    template<int J> static __m512i perm(__m512i v) {
        if constexpr(J*sizeof(T)==4) return _mm512_shuffle_epi32(v,_MM_PERM_CDAB);
        else if constexpr(J*sizeof(T)==8) return _mm512_shuffle_epi32(v,_MM_PERM_BADC);
        else if constexpr(J*sizeof(T)==16) return _mm512_shuffle_i32x4(v,v,0xb1);
        else return _mm512_shuffle_i32x4(v,v,0x4e);
    }
};

// Compile-time bitonic network over V ZMM registers.
template<class T,int V,int K,int J,int I=0>
inline void stage(__m512i (&v)[V]) {
    using S=simd<T>; constexpr int L=S::L;
    if constexpr(I<V) {
        if constexpr(J>=L) {
            constexpr int other=I^(J/L);
            if constexpr(I<other) {
                auto a=S::lo(v[I],v[other]), b=S::hi(v[I],v[other]);
                if constexpr(((I*L)&K)==0) { v[I]=a; v[other]=b; }
                else { v[I]=b; v[other]=a; }
            }
        } else {
            constexpr unsigned m = []{unsigned r=0; for(int q=0;q<L;++q){if(bool(q&J)!=bool((I*L+q)&K)){r|=1u<<q;}} return r;}();
            auto b=S::template perm<J>(v[I]);
            v[I]=S::blend(static_cast<typename S::M>(m),S::lo(v[I],b),S::hi(v[I],b));
        }
        stage<T,V,K,J,I+1>(v);
    }
}
template<class T,int V,int K=2,int J=1>
inline void network(__m512i (&v)[V]) {
    stage<T,V,K,J>(v);
    if constexpr(J>1) network<T,V,K,J/2>(v);
    else if constexpr(K<V*simd<T>::L) network<T,V,K*2,K>(v);
}
template<class T,int V> inline void small(T* a,int n) {
    using S=simd<T>; constexpr int L=S::L;
    __m512i v[V]; const auto pad=S::splat(std::numeric_limits<T>::max());
    for(int i=0;i<V;++i) {
        const int off=i*L;
        if(off>=n) v[i]=pad;
        else if(n-off>=L) v[i]=_mm512_loadu_si512(a+off);
        else v[i]=S::load(a+off,S::mask(unsigned(n-off)),pad);
    }
    network<T,V>(v);
    for(int i=0;i<V;++i) {
        const int off=i*L;
        if(off>=n) break;
        if(n-off>=L) _mm512_storeu_si512(a+off,v[i]);
        else S::store(a+off,S::mask(unsigned(n-off)),v[i]);
    }
}
template<class T> inline void small_sort(T* a,int n) {
    constexpr int L=simd<T>::L;
    if(n<=1) return;
    if(n<=L) small<T,1>(a,n);
    else if(n<=2*L) small<T,2>(a,n);
    else if(n<=4*L) small<T,4>(a,n);
    else small<T,8>(a,n);
}

// In-place partition: preload both ends, always read from the side with less slack.
template<class T,bool Strict> inline void emit(__m512i v,typename simd<T>::M valid,__m512i pivot,T*& ol,T*& orr) {
    using S=simd<T>; using M=typename S::M;
    M m=S::template compare<Strict>(v,pivot);
    M ml=M(m&valid), mr=M(~m&valid);
    unsigned nl=__builtin_popcount(unsigned(ml)), nr=__builtin_popcount(unsigned(valid))-nl;
    orr-=nr;
    S::compress(ol,ml,v); S::compress(orr,mr,v); ol+=nl;
}
template<class T,bool Strict=true> T* partition(T* a,int n,T p) {
    using S=simd<T>; constexpr int L=S::L;
    if(n<2*L){
        auto ok = [p](T x){return Strict?x<p:x<=p;};
        int lng = 0;
        int rok = n-1;
        while (true){
            while (lng < n && ok(a[lng])){lng++;}
            while (rok >= 0 && !ok(a[rok])){rok--;}
            if (lng < rok){std::swap(a[lng], a[rok]);}
            else{return a+lng;}
        }
    }
    T* l=a+L; T* r=a+n-L; T* ol=a; T* orr=a+n;
    auto first=_mm512_loadu_si512(a), last=_mm512_loadu_si512(r);
    const auto pivot=S::splat(p); const auto full=S::mask(L);
    while(r-l>=L) {
        __m512i v;
        if(l-ol<orr-r) { v=_mm512_loadu_si512(l); l+=L; }
        else { r-=L; v=_mm512_loadu_si512(r); }
        emit<T,Strict>(v,full,pivot,ol,orr);
    }
    if(l!=r) {
        auto m=S::mask(unsigned(r-l));
        auto v=S::load(l,m,_mm512_setzero_si512());
        emit<T,Strict>(v,m,pivot,ol,orr);
    }
    emit<T,Strict>(first,full,pivot,ol,orr);
    emit<T,Strict>(last,full,pivot,ol,orr);
    return ol;
}
template<class T> inline T choose_pivot(const T* a,int n) {
    T s[9]; const auto step=(n-1)/8;
    for(int i=0;i<8;++i){s[i]=a[i*step];} s[8]=a[n-1];
    auto med=[](T x,T y,T z){return std::max(std::min(x,y),std::min(std::max(x,y),z));};
    return med(med(s[0],s[1],s[2]),med(s[3],s[4],s[5]),med(s[6],s[7],s[8]));
}
template<class T> void quick(T* a,int n,int depth) {
    constexpr int cutoff=8*simd<T>::L;
    while(n>cutoff) {
        // if(depth==0) { std::make_heap(a,a+n); std::sort_heap(a,a+n); return; }
        --depth; const T p=choose_pivot(a,n);
        T* mid=partition<T,true>(a,n,p); int left=mid-a;
        T* right=mid;
        // Remove equal keys when the lower partition is very small.
        if(left<n/8) right=partition<T,false>(mid,n-left,p);
        int nr=a+n-right;
        if(left<nr) { quick(a,left,depth); a=right; n=nr; }
        else { quick(right,nr,depth); n=left; }
    }
    small_sort(a,n);
}
template<class T> void quick_sort(T* a,int n) {
    if(n<2) return;
    int d=0; for(auto x=n;x>1;x>>=1) ++d;
    quick(a,n,2*d);
}

// Cache-aware LSD radix sort. 8 bits/pass; buffered bucket writes.
template<class T,bool Buffered=true> void radix(T* a,int n) {
    using U=std::make_unsigned_t<T>;
    constexpr unsigned P=sizeof(T), R=256, L=simd<T>::L;
    if(n<2) return;
    if(n>std::numeric_limits<uint>::max()) { quick_sort(a,n); return; }
    alignas(64) uint hist[P][R]{};
    for(int i=0;i<n;++i) {
        U x=U(a[i]);
        for(unsigned p=0;p<P;++p) ++hist[p][unsigned(x>>(p*8))&255];
    }
    bool active[P]; unsigned passes=0;
    for(unsigned p=0;p<P;++p) {
        active[p]=hist[p][unsigned(U(a[0])>>(p*8))&255]!=n; passes+=active[p];
    }
    if(!passes) return;
    T* tmp = new T[n];
    T* src=a; T* dst=tmp; alignas(64) T buf[R][L]{};
    for(unsigned p=0;p<P;++p) {
        if(!active[p]) continue;
        const unsigned shift=p*8, flip=std::is_signed_v<T> && (p==P-1?128u:0u);
        uint pos[R]; uint sum=0;
        for(unsigned j=0;j<R;++j) { unsigned b=j^flip; pos[b]=sum; sum+=hist[p][b]; }
        if constexpr(Buffered) {
            unsigned used[R]{};
            for(int i=0;i<n;++i) {
                const T x=src[i]; unsigned b=unsigned(U(x)>>shift)&255;
                unsigned k=used[b]; buf[b][k++]=x;
                if(k==L) {
                    _mm512_storeu_si512(dst+pos[b],_mm512_load_si512(buf[b]));
                    pos[b]+=L; k=0;
                }
                used[b]=k;
            }
            for(unsigned b=0;b<R;++b) if(used[b])
                simd<T>::store(dst+pos[b],simd<T>::mask(used[b]),_mm512_load_si512(buf[b]));
        } else {
            for(int i=0;i<n;++i) { T x=src[i]; dst[pos[unsigned(U(x)>>shift)&255]++]=x; }
        }
        std::swap(src,dst);
    }
    if(src!=a){for (int i = 0; i < n; i++){a[i] = src[i];}}
    delete[] tmp;
}
// For large arrays with only a few varying bytes. Count only active digits.
template<class T> auto varying_bits(const T* a,int n) {
    using U=std::make_unsigned_t<T>;
    U diff=0, first=U(a[0]);
    for(int i=0;i<n;++i) diff|=U(a[i])^first;
    return diff;
}
template<class T> void narrow_radix(T* a,int n,std::make_unsigned_t<T> diff) {
    using U=std::make_unsigned_t<T>;
    if(!diff) return;
    unsigned shifts[sizeof(T)], passes=0;
    for(unsigned p=0;p<sizeof(T);++p) if((diff>>(8*p))&255) shifts[passes++]=8*p;
    if(passes==1) {
        // With a single varying byte all keys in a bucket are identical.
        const unsigned shift=shifts[0], flip = std::is_signed_v<T> && shift == 8*(sizeof(T) - 1) ? 128u : 0u;
        int count[256]{}; T value[256]{};
        for(int i=0;i<n;++i) {
            unsigned b=(unsigned(U(a[i])>>shift)&255)^flip;
            ++count[b]; value[b]=a[i];
        }
        for(unsigned b=0;b<256;++b) if(count[b]){{for (int i = 0, cnt = count[b]; i < cnt; i++){a[i] = value[b];}} a+=count[b];}
        return;
    }
    T* tmp = new T[n];
    T* src=a; T* dst=tmp;
    for(unsigned p=0;p<passes;++p) {
        unsigned shift=shifts[p], flip = std::is_signed_v<T> && shift == 8*(sizeof(T) - 1) ? 128u : 0u;
        int count[256]{}, pos[256];
        for(int i=0;i<n;++i) ++count[(unsigned(U(src[i])>>shift)&255)^flip];
        int sum=0;
        for(unsigned b=0;b<256;++b) {pos[b]=sum; sum+=count[b];}
        for(int i=0;i<n;++i) {T x=src[i];dst[pos[(unsigned(U(x)>>shift)&255)^flip]++]=x;}
        std::swap(src,dst);
    }
    if(src!=a){for (int i = 0; i < n; i++){a[i] = src[i];}}
    delete[] tmp;
}

// Cache-aware MSD radix front end: split on highest varying byte, then sort
// cache-sized buckets with the SIMD kernel (or recurse for very large buckets).
template<class T> void msd(T* a, T* tmp, int n) {
    using U=std::make_unsigned_t<T>;
    constexpr int leaf=std::is_same_v<T,int>? (1u<<17):(1u<<16);
    if(n<=leaf) { quick_sort(a,n); return; }
    U diff=varying_bits(a,n);
    if(!diff) return;
    unsigned shift=0;
    for(U x=diff; x>255; x>>=8) shift+=8;
    const unsigned flip=std::is_signed_v<T> && shift == 8*(sizeof(T) - 1) ? 128u : 0u;
    int count[256]{}, begin[256], pos[256];
    for(int i=0;i<n;++i) ++count[(unsigned(U(a[i])>>shift)&255)^flip];
    int sum=0;
    for(unsigned b=0;b<256;++b) { begin[b]=pos[b]=sum; sum+=count[b]; }
    for(int i=0;i<n;++i) {
        T x=a[i]; tmp[pos[(unsigned(U(x)>>shift)&255)^flip]++]=x;
    }
    for(unsigned b=0;b<256;++b) if(count[b]) {
        // Copy each finished bucket back while it is still cache-hot.
        msd(tmp+begin[b],a+begin[b],count[b]);
        {for (int i = 0, offset = begin[b], cnt = count[b]; i < cnt; i++){a[i+offset] = tmp[i+offset];}}
    }
}
template<class T> void msd_sort(T* a,int n) {
    if(n<2) return;
    T* tmp = new T[n];
    msd(a,tmp,n);
    delete[] tmp;
}
#pragma GCC pop_options
} // detail

inline bool has_avx512() { return __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("popcnt"); }
// Automatic policy is tuned conservatively for full-width random data.
// Forced modes are provided for benchmarking and judge-specific tuning.
enum class policy { automatic, simd_quick, radix_msd, radix_lsd };
template<class T> inline void sort(T* a,int n,policy mode=policy::automatic) {
    static_assert(std::is_same_v<T,int> || std::is_same_v<T,long long> || std::is_same_v<T,uint> || std::is_same_v<T,unsigned long long>);
    static_assert(sizeof(int)==4 && sizeof(long long)==8);
    if(n<2) return;
    if(!has_avx512()){a1073741824::quick_sort(a,n); return;}
    if(mode==policy::radix_msd) { detail::msd_sort(a,n); return; }
    if(mode==policy::radix_lsd) { detail::radix<T,false>(a,n); return; }
    if(mode==policy::automatic && n>= (1u<<16)) {
        auto diff=detail::varying_bits(a,n);
        if(!diff) return;
        unsigned bytes=0;
        for(auto x=diff;x;x>>=8) bytes+=(x&255)!=0;
        if(bytes<=2) { detail::narrow_radix(a,n,diff); return;}
    }
    detail::quick_sort(a,n);
}
} // hybrid_sort


template<typename T> inline constexpr void quick_sort(T* A, int n) requires has_compare_operator<T> {
    if (n <= 10){insertion_sort(A, n); return;}
    T pivot = hybrid_sort::detail::choose_pivot(A, n);
    auto ok = [pivot](T x){return x < pivot;};
    int lng = 0;
    int rok = n-1;
    while (true){
        while (lng < n && ok(A[lng])){lng++;}
        while (rok >= 0 && !ok(A[rok])){rok--;}
        if (lng < rok){std::swap(A[lng], A[rok]);}
        else{break;}
    }
    lng = max(lng, 1);
    quick_sort(A, lng);
    quick_sort(A+lng, n-lng);
}
template<typename T> inline constexpr void insertion_sort(T* A, int n) requires has_compare_operator<T> {
    for (int i = 1; i < n; i++){
        if (A[i] < A[i-1]){
            int j = i;
            T tmp = A[i];
            do {
                A[j] = A[j-1];
                j--;
            } while (j > 0 && tmp < A[j-1]);
            A[j] = tmp;
        }
    }
}
template<typename T, std::predicate<T, T> Compare>
inline constexpr void quick_sort(T* A, int n, Compare compare_function) {
    if (n <= 10){insertion_sort(A, n); return;}
    auto med=[compare_function](T x,T y,T z){
        bool a = compare_function(x,y);
        T b = a ? x : y;
        T c = a ? y : x;
        T d = compare_function(c,z) ? c : z;
        return compare_function(b,d) ? d : b;
    };
    T pivot = med(A[0], A[(n-1)/2], A[n-1]);
    auto ok = [pivot](T x){return x < pivot;};
    int lng = 0;
    int rok = n-1;
    while (true){
        while (lng < n && ok(A[lng])){lng++;}
        while (rok >= 0 && !ok(A[rok])){rok--;}
        if (lng < rok){std::swap(A[lng], A[rok]);}
        else{break;}
    }
    lng = max(lng, 1);
    quick_sort(A, lng);
    quick_sort(A+lng, n-lng);
}
template<typename T, std::predicate<T, T> Compare>
inline constexpr void insertion_sort(T* A, int n, Compare compare_function) {
    for (int i = 1; i < n; i++){
        if (compare_function(A[i],A[i-1])){
            int j = i;
            T tmp = A[i];
            do {
                A[j] = A[j-1];
                j--;
            } while (j > 0 && compare_function(tmp,A[j-1]));
            A[j] = tmp;
        }
    }
}
template<typename T> inline constexpr void sort(T* ptr, int N){
    if constexpr (std::is_same_v<T,int> || std::is_same_v<T,long long> || std::is_same_v<T,uint> || std::is_same_v<T,unsigned long long>){
        hybrid_sort::sort(ptr, N);
    }
    else{
        quick_sort(ptr, N);
    }
}
template<typename T, std::predicate<T, T> Compare> inline constexpr void sort(T* ptr, int N, Compare compare_function){
    quick_sort(ptr,N,compare_function);
}
template<typename container>
container::value_type sum(const container& A){
    typename container::value_type init = container::value_type();
    for (auto& v : A){
        init += v;
    }
    return init;
}
template<typename container, typename res_type>
res_type sum(const container& A, res_type init){
    for (auto& v : A){
        init += v;
    }
    return init;
}
template<typename container>
container sorted(container A, bool reverse = false){
    sort(A.data(), A.size());
    if (reverse){std::reverse(A.begin(), A.end());}
    return A;
}
template<typename container, std::predicate<typename container::value_type, typename container::value_type> Compare>
container sorted(container A, Compare compare_function){
    sort(A.data(), A.size(), compare_function);
    return A;
}
// template<typename container>
// container sorted(container A, const function<bool(typename container::value_type, typename container::value_type)>& f){
//     sort(A.begin(), A.end(), f);
//     return A;
// }
template<typename container>
container reversed(container A){
    std::reverse(A.begin(), A.end());
    return A;
}
}









#endif /* GENERAL__algorithm_sum_HPP_ */
