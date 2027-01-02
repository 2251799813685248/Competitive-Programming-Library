#pragma once
#ifndef PRIORITY__deque_HPP_
#define PRIORITY__deque_HPP_


#include <error_output.hpp>
#include <iterator>
#include <utility>
#include <list.hpp>
#include <cmath>
#include <algorithm>

namespace a1073741824{

/// @brief 両端優先度付きキュー
/// @tparam T 
template<typename T>
struct priority_deque{
    private:
    list<T> A;
    void adjust_max_heap_from_bottom(int idx){
        while (idx > 0){
            if (A[((idx-1)>>1)&-2] < A[idx]){
                std::swap(A[((idx-1)>>1)&-2], A[idx]);
            }
            else{return;}
            idx--;
            idx>>=1;
            idx&=-2;
        }
    }
    void adjust_min_heap_from_bottom(int idx){
        while (idx > 1){
            if (A[idx] < A[((idx-2)>>1)|1]){
                std::swap(A[idx], A[((idx-2)>>1)|1]);
            }
            else{return;}
            idx-=2;
            idx>>=1;
            idx|=1;
        }
    }
    void build_heap(){
        for (int i = A.size()-1; i >= 0; i--){
            if ((i&1) && A[i-1] < A[i]){std::swap(A[i-1], A[i]);}
            
            int n = A.size();
            int t = i;
	        if (t&1){
	            while (2*t+1 < n){
	        	int c = 2*t+3;
	        	if (n <= c || A[c-2] < A[c]) c -= 2;
                if (c < n && A[c] < A[t]){std::swap(A[t], A[c]); t = c;}
	        	else break;
	            }
	        } else {
	            while (2*t+2 < n){
	        	int c = 2*t+4;
	        	if (n <= c || A[c] < A[c-2]) c -= 2;
                if (c < n && A[t] < A[c]){std::swap(A[t], A[c]); t = c;}
	        	else break;
	            }
	        }
            if ((t|1) < (int)A.size() && A[t&-2] < A[t|1]){
	            std::swap(A[t&-2], A[t|1]);
	            t ^= 1;
	        }
        
	        int p;
	        while (i < t && A[p=(((t>>1)-1)&-2)] < A[t]){
	            std::swap(A[p], A[t]);
	            t = p;
	        }
	        while (i < t && A[t] < A[p=(((t>>1)-1)|1)]){
	            std::swap(A[p], A[t]);
	            t = p;
	        }
        }
    }
#ifdef DEBUG_a1073741824
    inline constexpr void assert_empty() const {
        if (A.empty()){
            log_error("IndexError: operation on  an empty priority_deque");
        }
    }
#endif
    public:
    priority_deque(const list<T>& B){
        A = B;
        build_heap();
    }
    priority_deque(){}
    void push(const T& value){
        if (A.size()&1){
            if (A.back() < value){
                A.insert(std::prev(A.end()), value);
                adjust_max_heap_from_bottom(A.size()-2);
            }
            else{
                A.append(value);
                adjust_min_heap_from_bottom(A.size()-1);
            }
        }
        else{
            A.append(value);
            if (A.size() == 1){return;}
            if (A[((A.size()-2)>>1)&-2] < A.back()){
                adjust_max_heap_from_bottom(A.size()-1);
            }
            else if (A.back() < A[((A.size()-2)>>1)|1]){
                std::swap(A.back(), A[((A.size()-2)>>1)|1]);
                adjust_min_heap_from_bottom(((A.size()-2)>>1)|1);
            }
        }
    }
    T pop_min(){
#ifdef DEBUG_a1073741824
        assert_empty();
#endif
        if (A.size() == 1){T temp = std::move(A[0]); A.pop(); return temp;}
        T ret = std::move(A[1]);
        A[1] = A.back();
        A.pop();
        int idx = 1;
        while ((idx<<1)+1 < A.size()){
            if ((idx<<1)+3 < A.size()){
                if (A[idx] < A[(idx<<1)+1] && A[idx] < A[(idx<<1)+3]){
                    return ret;
                }
                if (A[(idx<<1)+1] < A[(idx<<1)+3]){
                    std::swap(A[idx], A[(idx<<1)+1]);
                    idx<<=1;
                    idx+=1;
                }
                else{
                    std::swap(A[idx], A[(idx<<1)+3]);
                    idx<<=1;
                    idx+=3;
                }
            }
            else{
                if (A[(idx<<1)+1] < A[idx]){
                    std::swap(A[idx], A[(idx<<1)+1]);
                }
                idx<<=1;
                idx+=1;
                break;
            }
        }
        if (A.size() < 2){return ret;}
        if (A[idx-1] < A[idx]){
            std::swap(A[idx], A[idx-1]);
            adjust_max_heap_from_bottom(idx-1);
        }
        return std::move(ret);
    }
    T pop_max(){
#ifdef DEBUG_a1073741824
        assert_empty();
#endif
        T ret = std::move(A[0]);
        A[0] = A.back();
        A.pop();
        int idx = 0;
        while ((idx<<1)+2 < A.size()){
            if ((idx<<1)+4 < A.size()){
                if (A[(idx<<1)+2] < A[idx] && A[(idx<<1)+4] < A[idx]){
                    return ret;
                }
                if (A[(idx<<1)+2] < A[(idx<<1)+4]){
                    std::swap(A[idx], A[(idx<<1)+4]);
                    idx<<=1;
                    idx+=4;
                }
                else{
                    std::swap(A[idx], A[(idx<<1)+2]);
                    idx<<=1;
                    idx+=2;
                }
            }
            else{
                if (A[idx] < A[(idx<<1)+2]){
                    std::swap(A[idx], A[(idx<<1)+2]);
                }
                idx<<=1;
                idx+=2;
                break;
            }
        }
        if (A.size() < 2){return ret;}
        if (idx+1 == A.size()){
            if (A.back() < A[((idx-1)>>1)|1]){
                std::swap(A.back(), A[((idx-1)>>1)|1]);
                adjust_min_heap_from_bottom(((idx-1)>>1)|1);
            }
        }
        else{
            if (A[idx] < A[idx+1]){
                std::swap(A[idx], A[idx+1]);
                adjust_min_heap_from_bottom(idx+1);
            }
        }
        return std::move(ret);
    }
    inline constexpr T get_min() const {
#ifdef DEBUG_a1073741824
        assert_empty();
#endif
        return A.size() > 1 ? A[1] : A[0];
    }
    inline constexpr T get_max() const {
#ifdef DEBUG_a1073741824
        assert_empty();
#endif
        return A[0];
    }
    inline constexpr bool empty() const {return A.empty();}
    inline constexpr ll size() const {return A.size();}

};


}
#endif /* PRIORITY__deque_HPP_ */
