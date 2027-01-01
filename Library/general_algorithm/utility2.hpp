#pragma once
#ifndef GENERAL__algorithm_sum_HPP_
#define GENERAL__algorithm_sum_HPP_

#include <list.hpp>
using namespace std;
using ll = long long;


template<typename T>
inline constexpr void radix_sort(T* A, int N){

}

template<typename T>
inline constexpr void sort(T* ptr, int N){
    if constexpr (is_integral<T>() || is_same_v<T, __int128_t>
    #ifdef BOOST_VERSION
    || is_same_v<T, boost::multiprecision::cpp_int>
    #endif
    ){
        radix_sort(ptr, N);
    }
    // std::sort(ptr, ptr+N);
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
container sorted(container A){
    sort(A.begin(), A.end());
    return A;
}
template<typename container>
container sorted_reverse(container A){
    sort(A.begin(), A.end(), [](const typename container::value_type& a, const typename container::value_type& b){return a > b;});
    return A;
}
template<typename container>
container sorted(container A, const function<bool(typename container::value_type, typename container::value_type)>& f){
    sort(A.begin(), A.end(), f);
    return A;
}
template<typename container>
container reversed(container A){
    reverse(A.begin(), A.end());
    return A;
}




#endif /* GENERAL__algorithm_sum_HPP_ */