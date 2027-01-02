#pragma once
#ifndef ARRAY_HPP_
#define ARRAY_HPP_

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <tuple>
#include <type_traits>
#include <utility>

namespace a1073741824{

template<typename T, int N>
class array{
    using value_type = T;
    static constexpr int capacity = N;
    static_assert(N >= 1, "N >= 1");
    public:

    inline constexpr array(T init = T()){for (int i = 0; i < N; i++){A[i] = init;}}
    inline constexpr array(std::initializer_list<T> init){
#ifdef DEBUG_a1073741824
        if (N != init.size()){std::abort();}
#endif
        auto itr = init.begin();
        for (int i = 0; i < N; i++){
            A[i] = *itr;
            ++itr;
        }
    };
    inline constexpr array(const array<T,N>& other){
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                std::memcpy(A, other.A, N*sizeof(T));
                return;
            }
        }
        for (int i = 0; i < N; i++){
            A[i] = other.A[i];
        }
    }
    inline constexpr array(array<T,N>&& other) noexcept {
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                std::memcpy(A, other.A, N*sizeof(T));
                return;
            }
        }
        for (int i = 0; i < N; i++){
            A[i] = other.A[i];
        }
    }

    inline constexpr array& operator=(const array<T,N>& other){
        if (this == &other){return *this;}
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                std::memcpy(A, other.A, N*sizeof(T));
                return *this;
            }
        }
        for (int i = 0; i < N; i++){A[i] = other.A[i];}
        return *this;
    }
    inline constexpr array& operator=(array<T,N>&& other) noexcept {
        if (this == &other){return *this;}
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                std::memcpy(A, other.A, N*sizeof(T));
                return *this;
            }
        }
        for (int i = 0; i < N; i++){A[i] = other.A[i];}
        return *this;
    }
    inline constexpr bool operator==(const array<T,N>& other) const {
        bool res = true;
        for (int i = 0; i < N; i++){
            if (A[i] != other.A[i]){
                res = false;
                break;
            }
        }
        return res;
    }
    inline constexpr bool operator!=(const array<T,N>& other) const {
        return !(this->operator==(other));
    }
    inline constexpr bool operator<(const array<T,N>& other) const {
        int lcp_back = 0;
        for (int i = 0; i < N; i++){
            if (A[i] != other.A[i]){break;}
            lcp_back++;
        }
        if (lcp_back == N){return false;}
        else{return A[lcp_back] < other.A[lcp_back];}
    }
    inline constexpr bool operator<=(const array<T,N>& other) const {
        int lcp_back = 0;
        for (int i = 0; i < N; i++){
            if (A[i] != other.A[i]){break;}
            lcp_back++;
        }
        if (lcp_back == N){return true;}
        else{return A[lcp_back] < other.A[lcp_back];}
    }
    inline constexpr bool operator>(const array<T,N>& other) const {return other < *this;}
    inline constexpr bool operator>=(const array<T,N>& other) const {return other <= *this;}



    inline constexpr const T& operator[](int idx) const {
#ifdef DEBUG_a1073741824
        check_index(idx);
#endif
#ifdef LIST_NEGATIVE_INDEX
        if (idx < 0){idx += N;}
#endif
        return A[idx];
    }
    inline constexpr T& operator[](int idx){
#ifdef DEBUG_a1073741824
        check_index(idx);
#endif
#ifdef LIST_NEGATIVE_INDEX
        if (idx < 0){idx += N;}
#endif
        return A[idx];
    }
    inline constexpr T* data() {return A;}
    inline constexpr const T* data() const {return A;}
    inline constexpr long long size() const {return N;}

    private:
#ifdef DEBUG_a1073741824
    inline constexpr void check_index(int idx) const {
#ifdef LIST_NEGATIVE_INDEX
        constexpr int min_idx = -N;
#else
        constexpr int min_idx = 0;
#endif
        if (idx < min_idx || idx >= N){std::abort();}
    }
#endif
    T A[N];
};

template<std::size_t I, typename T, int N>
constexpr T& get(array<T, N>& a) noexcept {
    static_assert(I < static_cast<std::size_t>(N), "array index out of bounds");
    return a[static_cast<int>(I)];
}

template<std::size_t I, typename T, int N>
constexpr const T& get(const array<T, N>& a) noexcept {
    static_assert(I < static_cast<std::size_t>(N), "array index out of bounds");
    return a[static_cast<int>(I)];
}

template<std::size_t I, typename T, int N>
constexpr T&& get(array<T, N>&& a) noexcept {
    return std::move(get<I>(a));
}

template<std::size_t I, typename T, int N>
constexpr const T&& get(const array<T, N>&& a) noexcept {
    return std::move(get<I>(a));
}

}

namespace std {

template<typename T, int N>
struct tuple_size<a1073741824::array<T, N>>
    : integral_constant<size_t, N> {};

template<size_t I, typename T, int N>
struct tuple_element<I, a1073741824::array<T, N>> {
    static_assert(I < static_cast<size_t>(N), "array index out of bounds");
    using type = T;
};

}

#endif /* ARRAY_HPP_ */
