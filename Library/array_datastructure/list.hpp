#pragma once
#ifndef LIST__HPP_
#define LIST__HPP_

#include <algorithm>
#include <cstring>
#include <iterator>
#include <new>
#include <type_traits>
#include <utility>
#include <functional>
#include <error_output.hpp>
#include <utility2.hpp>
#include <initializer_list>


namespace a1073741824{

using uint = unsigned int;
using ll = long long;

namespace list_requires{
    template<typename T> concept has_identity = requires (){T();};
    template<typename T> concept has_plus_operator = requires (T a, T b){a+b;};
    template<typename T> concept has_compare_operator = requires (T a, T b){a < b;};
    template<typename T> concept has_equal_operator = requires (T a, T b){a == b; a != b;};
}

/// @brief 動的配列
template<typename T>
class list{
    public:

    using value_type = T;

    inline constexpr list(): sz_(0), max_sz_(0), A(nullptr){}
    inline constexpr list(uint sz): sz_(sz), max_sz_(sz){
        if (sz == 0){A = nullptr; return;}
#ifdef DEBUG_a1073741824
        if (sz > 214748367){log_error("ValueError: too large or negative size");}
#endif
        A = static_cast<T*>(::operator new(sizeof(T)*sz_));
#ifdef DEBUG_a1073741824
        if (A == nullptr){log_error("MomoryError: failed to allocate memory");}
#endif
        for (int i = 0; i < sz_; i++){new(&A[i]) T();}
    }
    inline constexpr list(uint sz, T elem): sz_(sz), max_sz_(sz){
        if (sz == 0){A = nullptr; return;}
#ifdef DEBUG_a1073741824
        if (sz > 2147483647){log_error("ValueError: too large or negative size");}
#endif
        A = static_cast<T*>(::operator new(sizeof(T)*sz_));
#ifdef DEBUG_a1073741824
        if (A == nullptr){log_error("MemoryError: failed to allocate memory");}
#endif
        for (int i = 0; i < sz_; i++){
            new(&A[i]) T(elem);
        }
    }
    inline constexpr list(std::initializer_list<T> init): sz_(init.size()), max_sz_(init.size()){
        A = static_cast<T*>(::operator new(sizeof(T)*sz_));
#ifdef DEBUG_a1073741824
        if (A == nullptr){log_error("MemoryError: failed to allocate memory");}
#endif
        auto itr = init.begin();
        for (int i = 0; i < sz_; i++){
            new(&A[i]) T(*itr);
            ++itr;
        }
    };
    // constexpr list<ll>(const range& r){
    //     if (r.step_ == 0){log_error("ValueError: step argument must not be zero");}
    //     if (r.step_ > 0){
    //         int imax = r.begin_ >= r.end_ ? 0 : (r.end_-r.begin_+r.step_-1)/r.step_;
    //         sz_ = imax;
    //         max_sz_ = imax;
    //         A = new T[sz_]{};
    //         if (A == nullptr){log_error("MemoryError: failed to allocate memory");}
    //         for (int i = 0; i < imax; i++){
    //             int target = r.begin_+r.step_*i;
    //             A[i] = target;
    //         }    
    //     }
    //     else{
    //         int imax = r.end_ >= r.begin_ ? 0 : (r.begin_-r.end_-r.step_-1)/(-r.step_);
    //         sz_ = imax;
    //         max_sz_ = imax;
    //         A = new T[sz_]{};
    //         if (A == nullptr){log_error("MemoryError: failed to allocate memory");}
    //         for (int i = 0; i < imax; i++){
    //             int target = r.begin_+r.step_*i;
    //             A[i] = target;
    //         }
    //     }
    // }
    inline constexpr list(const list<T>& other): sz_(other.sz_), max_sz_(other.max_sz_){
        A = static_cast<T*>(::operator new(sizeof(T)*max_sz_));
#ifdef DEBUG_a1073741824
        if (A == nullptr){log_error("MemoryError: failed to allocate memory");}
#endif
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                std::memcpy(A, other.A, sz_*sizeof(T));
                return;
            }
        }
        for (int i = 0; i < sz_; i++){
            new(&A[i]) T(other.A[i]);
        }
    }
    inline constexpr list(list<T>&& other) noexcept : sz_(other.sz_), max_sz_(other.max_sz_){
        A = other.A;
        other.sz_ = 0;
        other.max_sz_ = 0;
        other.A = nullptr;
    }
    inline constexpr ~list(){
        clear();
        ::operator delete(A);
    }

    class iterator{
        public:
        using difference_type = ll;
        using value_type = T;
        using pointer = T*;
        using reference = T&;
        using iterator_category = std::random_access_iterator_tag;
        
        iterator() = delete;
        constexpr iterator(const list* listptr_init, const int &idx_init): listptr(listptr_init), idx(idx_init){}

        inline constexpr value_type& operator* (){return listptr->A[this->check_idx()];}
        inline constexpr value_type* operator->(){return &listptr->A[this->check_idx()];}

        inline constexpr bool operator==(const iterator &other) const {return idx == other.idx;}
        inline constexpr bool operator!=(const iterator &other) const {return idx != other.idx;}
        inline constexpr bool operator<(const iterator &other) const {return idx < other.idx;}
        inline constexpr bool operator>(const iterator &other) const {return idx > other.idx;}
        inline constexpr bool operator<=(const iterator &other) const {return idx <= other.idx;}
        inline constexpr bool operator>=(const iterator &other) const {return idx >= other.idx;}

        inline constexpr iterator& operator++(){
            this->idx++;
            return *this;
        }
        inline constexpr iterator operator++(int){
            iterator temp = *this;
            this->idx++;
            return temp;
        }
        inline constexpr iterator& operator--(){
            this->idx--;
            return *this;
        }
        inline constexpr iterator operator--(int){
            iterator temp = *this;
            this->idx--;
            return temp;
        }

        inline constexpr iterator& operator+=(int amount){
            this->idx += amount;
            return *this;
        }
        inline constexpr iterator operator+(int amount) const {
            iterator temp = *this;
            temp.idx += amount;
            return temp;
        }
        inline constexpr iterator& operator-=(const int &amount){
            this->idx -= amount;
            return *this;
        }
        inline constexpr iterator operator-(const int &amount) const{
            iterator temp = *this;
            temp.idx -= amount;
            return temp;
        }

        inline constexpr difference_type operator-(const iterator &other) const{
            return idx - other.idx;
        }

        inline constexpr int index() const {
#ifdef DEBUG_a1073741824
            if (idx < 0 || idx > listptr->sz_){log_error("IteratorIndexError: index out of range(out of end). current size:", listptr->sz_, " target index:", idx);}
#endif
            return idx;
        }
        
        inline constexpr int check_idx() const {
#ifdef DEBUG_a1073741824
            if (idx < 0 || idx >= listptr->sz_){log_error("IteratorIndexError: index out of range. current size:", listptr->sz_, " target index:", idx);}
#endif
            return idx;
        }
        inline constexpr int check_idx_tolerate_end() const {
#ifdef DEBUG_a1073741824
            if (idx < 0 || idx > listptr->sz_){log_error("IteratorIndexError: index out of range(out of end). current size:", listptr->sz_, " target index:", idx);}
#endif
            return idx;
        }

        private:
        
        const list* listptr;
        int idx;
    };

    inline constexpr iterator begin(){return iterator(this, 0);}
    inline constexpr iterator begin() const {return iterator(this, 0);}
    inline constexpr iterator end(){return iterator(this, sz_);}
    inline constexpr iterator end() const {return iterator(this, sz_);}

    inline constexpr list& operator=(const list& other){
        if (this == &other){return *this;}
        sz_ = other.sz_;
        max_sz_ = other.max_sz_;
        ::operator delete(A);
        A = static_cast<T*>(::operator new(sizeof(T)*max_sz_));
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                std::memcpy(A, other.A, sz_*sizeof(T));
                return *this;
            }
        }
        for (int i = 0; i < sz_; i++){
            new (&A[i]) T(other.A[i]);
        }
        return *this;
    }
    inline constexpr list& operator=(list&& other) noexcept {
        if (this == &other){return *this;}
        ::operator delete(A);
        sz_ = other.sz_;
        max_sz_ = other.max_sz_;
        A = other.A;
        other.sz_ = 0;
        other.max_sz_ = 0;
        other.A = nullptr;
        return *this;
    }
    inline constexpr bool operator==(const list& other) const {
        if (sz_ != other.sz_){return false;}
        bool res = true;
        for (int i = 0; i < sz_; i++){
            if (A[i] != other.A[i]){
                res = false;
                break;
            }
        }
        return res;
    }
    inline constexpr bool operator!=(const list& other) const {
        return !(this->operator==(other));
    }
    inline constexpr bool operator<(const list& other) const {
        int lcp_back = 0;
        for (int i = 0, sz2 = std::min(sz_, other.sz_); i < sz2; i++){
            if (A[i] != other.A[i]){break;}
            lcp_back++;
        }
        if (lcp_back == sz_ && lcp_back == other.sz_){return false;}
        else if (lcp_back == sz_){return true;}
        else if (lcp_back == other.sz_){return false;}
        else{return A[lcp_back] < other.A[lcp_back];}
    }
    inline constexpr bool operator<=(const list& other) const {
        int lcp_back = 0;
        for (int i = 0, sz2 = std::min(sz_, other.sz_); i < sz2; i++){
            if (A[i] != other.A[i]){break;}
            lcp_back++;
        }
        if (lcp_back == sz_ && lcp_back == other.sz_){return true;}
        else if (lcp_back == sz_){return true;}
        else if (lcp_back == other.sz_){return false;}
        else{return A[lcp_back] < other.A[lcp_back];}
    }
    inline constexpr bool operator>(const list& other) const {return other < *this;}
    inline constexpr bool operator>=(const list& other) const {return other <= *this;}
    inline constexpr list& operator+=(const list& other){
        for (int i = 0, sz2 = other.size(); i < sz2; i++){
            append(other.A[i]);
        }
        return *this;
    }
    inline constexpr list operator+(const list& other) const {
        return list(*this) += other;
    }
    inline constexpr list& operator+=(const T& val){
        append(val);
        return *this;
    }
    inline constexpr list operator+(const T& val) const {
        return list(*this) += val;
    }

    template<typename... constructor_args>
    inline constexpr void emplace(constructor_args&&... args){
        if (sz_ < max_sz_){
            new(&A[sz_]) T(std::forward<constructor_args>(args)...);
            sz_++;
        }
        else{
            max_sz_ = next_capacity();
            T* B = static_cast<T*>(::operator new(sizeof(T)*max_sz_));
            new(&B[sz_]) T(std::forward<constructor_args>(args)...);
            for (int i = 0; i < sz_; i++){new(&B[i]) T(std::move(A[i]));}
            sz_++;
            ::operator delete(A);
            A = B;
        }
    }
    inline constexpr void append(const T& val){emplace(val);}
    inline constexpr void append(T&& val){emplace(std::move(val));}
    inline constexpr T pop(){
#ifdef DEBUG_a1073741824
        if (sz_ == 0){log_error("IndexError: pop from empty list");}
#endif
        sz_--;
        auto res = std::move(A[sz_]);
        A[sz_].~T();
        return std::move(res);
    }
    inline constexpr void reserve(uint new_sz){
#ifdef DEBUG_a1073741824
        if (new_sz > 2147483647){log_error("ValueError: too large or negative size");}
#endif
        if ((int)new_sz <= max_sz_){return;}
        max_sz_ = new_sz;
        T* B = static_cast<T*>(::operator new(sizeof(T)*new_sz));
#ifdef DEBUG_a1073741824
        if (B == nullptr){log_error("MemoryError: failed to reallocate memory");}
#endif
        for (int i = 0; i < sz_; i++){new(&B[i]) T(std::move(A[i]));}
        ::operator delete(A);
        A = B;
    }
    inline constexpr void resize(uint new_sz, T elem = T()){
#ifdef DEBUG_a1073741824
        if (new_sz > 2147483647){log_error("ValueError: too large or negative size");}
#endif
        if ((int)new_sz <= max_sz_){
            while (sz_ > (int)new_sz){pop();}
            for (int i = sz_, new_sz_int = new_sz; i < new_sz_int; i++){new(&A[i]) T(elem);}
            sz_ = new_sz;
            return;
        }
        max_sz_ = new_sz + (new_sz >> 1);
        T* B = static_cast<T*>(::operator new(sizeof(T)*max_sz_));
#ifdef DEBUG_a1073741824
        if (B == nullptr){log_error("MemoryError: failed to reallocate memory");}
#endif
        for (int i = 0; i < sz_; i++){new(&B[i]) T(std::move(A[i]));}
        for (int i = sz_, new_sz_int = new_sz; i < new_sz_int; i++){new(&B[i]) T(elem);}
        sz_ = new_sz;
        ::operator delete(A);
        A = B;
    }
    template <std::input_or_output_iterator InputIterator> inline constexpr void assign(InputIterator first, InputIterator last){
        clear();
        reserve(last-first);
        while (first != last){append(*first); first++;}
    }
    inline constexpr void assign(uint n, const T& val){
        reserve(n);
        for (int i = 0, limit = std::min<int>(n, sz_); i < limit; i++){A[i] = val;}
        for (int i = sz_, limit = n; i < limit; i++){new(&A[i]) T(val);}
        for (int i = n; i < sz_; i++){A[i].~T();}
        sz_ = n;
    }
    /// @brief 指定された位置の直前に挿入し、その位置を返す。
    inline constexpr iterator insert(iterator pos, const T& val){
        const int idx = pos.check_idx_tolerate_end();
        if (idx == sz_){
            append(val);
            return pos;
        }
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                if (sz_ < max_sz_){
                    const T value(val);
                    std::memmove(A+idx+1, A+idx, sizeof(T)*(sz_-idx));
                    A[idx] = value;
                }else{
                    const int capacity = next_capacity();
                    T* replacement = static_cast<T*>(::operator new(sizeof(T)*capacity));
                    std::memcpy(replacement, A, sizeof(T)*idx);
                    new(replacement+idx) T(val);
                    std::memcpy(replacement+idx+1, A+idx, sizeof(T)*(sz_-idx));
                    ::operator delete(A);
                    A = replacement;
                    max_sz_ = capacity;
                }
                ++sz_;
                return pos;
            }
        }
        append(val);
        for (int i = idx; i < sz_-1; i++){std::swap(A[i], A[sz_-1]);}
        return pos;
    }
    /// @brief 指定された位置の直前に挿入する。戻り値なし
    inline constexpr void insert(iterator pos, iterator start, iterator end){
        int idx = pos.check_idx_tolerate_end();
        int startidx = start.check_idx_tolerate_end(), endidx = end.check_idx_tolerate_end();
#ifdef DEBUG_a1073741824
        if (startidx > endidx){log_error("IndexError: invalid interval: [start, end) = [", startidx, ",",  endidx, ")");}
#endif
        reserve(sz_+endidx-startidx);
        for (int i = sz_-1, dx = endidx-startidx; i >= idx; i--){
            if (i+dx >= sz_){new(&A[i+dx]) T(std::move(A[i]));}
            else{std::swap(A[i], A[i+dx]);}
        }
        for (int i = idx, limit = idx+endidx-startidx; i < limit; i++){
            A[i] = *start;
            ++start;
        }
        sz_ += endidx-startidx;
    }
    inline constexpr iterator erase(iterator pos){
        const int idx = pos.check_idx();
        erase_at(idx, idx+1);
        return pos;
    }
    inline constexpr iterator erase(iterator start, iterator end){
        int startidx = start.check_idx_tolerate_end(), endidx = end.check_idx_tolerate_end();
#ifdef DEBUG_a1073741824
        if (startidx > endidx){log_error("IndexError: invalid interval: [start, end) = [", startidx, ",",  endidx, ")");}
#endif
        erase_at(startidx, endidx);
        return end;
    }
    inline constexpr void clear(){
        for (int i = 0; i < sz_; i++){
            A[i].~T();
        }    
        sz_ = 0;
    }
    inline constexpr const T& operator[](int idx) const {
#ifdef DEBUG_a1073741824
        check_index(idx);
#endif
#ifdef LIST_NEGATIVE_INDEX
        if (idx < 0){idx += sz_;}
#endif
        return A[idx];
    }
    inline constexpr T& operator[](int idx){
#ifdef DEBUG_a1073741824
        check_index(idx);
#endif
#ifdef LIST_NEGATIVE_INDEX
        if (idx < 0){idx += sz_;}
#endif
        return A[idx];
    }
    inline constexpr T& front(){return (*this)[0];}
    inline constexpr const T& front() const {return (*this)[0];}
    inline constexpr T& back(){return (*this)[sz_-1];}
    inline constexpr const T& back() const {return (*this)[sz_-1];}
    inline constexpr list<T> operator[](int left, int right, int step = 1) const {
#ifdef DEBUG_a1073741824
        if (step == 0){log_error("ValueError: step argument must not be zero");}
#endif
        if (step > 0){
            int imax = left >= right ? 0 : (right-left+step-1)/step;
            list<T> B(imax);
            for (int i = 0; i < imax; i++){
                int target = left+step*i;
#ifdef DEBUG_a1073741824
                if (target < 0 || target >= sz_){log_error("IndexError: slice index out of range. current size:", sz_, " target index:", target);}
#endif
                B[i] = A[target];
            }
            return std::move(B);
        }
        else{
            int imax = right >= left ? 0 : (left-right-step-1)/(-step);
            list<T> B(imax);
            for (int i = 0; i < imax; i++){
                int target = left+step*i;
#ifdef DEBUG_a1073741824
                if (target < 0 || target >= sz_){log_error("IndexError: slice index out of range. current size:", sz_, " target index:", target);}
#endif
                B[i] = A[target];
            }
            return std::move(B);
        }
    }
    inline constexpr T* data() {return A;}
    inline constexpr const T* data() const {return A;}
    inline constexpr T sum() const requires list_requires::has_plus_operator<T> && list_requires::has_identity<T>{
        auto res = T();
        for (int i = 0; i < sz_; i++){
            res += A[i];
        }
        return res;
    }
    template<typename U> inline constexpr U sum(U init) const requires list_requires::has_plus_operator<T>{
        for (int i = 0; i < sz_; i++){
            init += A[i];
        }
        return init;
    }
    inline constexpr void sort(bool reverse = false) requires list_requires::has_compare_operator<T> {
        a1073741824::sort(A, sz_);
        if (reverse){this->reverse();}
    }
    template<std::predicate<T, T> Compare> inline constexpr void sort(Compare compare_function){
        a1073741824::sort(A, sz_, compare_function);
    }
    inline constexpr void sort_and_unique(){this->sort(); this->erase(std::unique(begin(), end()), end());}
    inline constexpr void reverse(){std::reverse(begin(), end());}
    inline constexpr ll count(const T& val){
        ll res = 0;
        for (int i = 0; i < sz_; i++){res += A[i] == val;}
        return res;
    }
    inline constexpr ll index(const T& val){
        for (int i = 0; i < sz_; i++){
            if (A[i] == val){
                return i;
            }
        }
        return -1;
    }
    inline constexpr ll rindex(const T& val){
        for (int i = sz_-1; i >= 0; i--){
            if (A[i] == val){
                return i;
            }
        }
        return -1;
    }
    inline constexpr list<ll> allindex(const T& val){
        list<ll> res;
        for (int i = 0; i < sz_; i++){
            if (A[i] == val){
                res.append(i);
            }
        }
        return res;
    }
    inline constexpr void apply(const std::function<T(T)>& f){for (int i = 0; i < sz_; i++){A[i] = f(A[i]);}}
    ///@brief リストをRLEする。{長さ, 値}のリストで返される。
    struct run_length_type{int len; T val;};
    inline constexpr list<run_length_type> RLE(){
        list<run_length_type> res;
        for (int l = 0, r = 0; l < sz_;){
            while (r < sz_ && A[l] == A[r]){
                r++;
            }
            res.append({r-l, A[l]});
            l = r;
        }
        return res;
    }
    inline constexpr iterator lower_bound(const T& val) const requires has_compare_operator<T> {return std::lower_bound(begin(), end(), val);}
    inline constexpr iterator lower_bound(const T& val, const std::function<bool(T,T)>& f) {return std::lower_bound(begin(), end(), val, f);}
    inline constexpr iterator upper_bound(const T& val) const requires has_compare_operator<T> {return std::upper_bound(begin(), end(), val);}
    inline constexpr iterator upper_bound(const T& val, const std::function<bool(T,T)>& f) {return std::upper_bound(begin(), end(), val, f);}
    inline constexpr ll size() const {return sz_;}
    inline constexpr ll maxsize() const {return max_sz_;}
    inline constexpr bool empty() const {return sz_ == 0;}
    inline constexpr void set_size(int new_size){sz_ = new_size;}
    inline constexpr void set_maxsize(int new_size){max_sz_ = new_size;}

    private:

    inline constexpr void erase_at(int first, int last){
        if (first == last){return;}
        const int count = last-first;
        if constexpr (std::is_trivially_copyable_v<T> && std::is_trivially_copy_assignable_v<T>){
            if (!std::is_constant_evaluated()){
                if (last < sz_){std::memmove(A+first, A+last, sizeof(T)*(sz_-last));}
                sz_ -= count;
                return;
            }
        }
        for (int i = last; i < sz_; ++i){std::swap(A[i-count], A[i]);}
        for (int i = sz_-count; i < sz_; ++i){A[i].~T();}
        sz_ -= count;
    }
    inline constexpr int next_capacity() const {
        return max_sz_ < 2 ? 2 : max_sz_+(max_sz_>>1);
    }

#ifdef DEBUG_a1073741824
    inline constexpr void check_index(int idx) const {
#ifdef LIST_NEGATIVE_INDEX
        const int min_idx = -sz_;
#else
        constexpr int min_idx = 0;
#endif
        if (idx < min_idx || idx >= sz_){log_error("IndexError: index out of range. current size:", sz_, " target index:", idx);}
    }
#endif

    int sz_;
    int max_sz_;
    T* A;
};

}

#endif /* LIST__HPP_ */
