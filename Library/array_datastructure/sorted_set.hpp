#ifndef SORTED_SET__HPP_
#define SORTED_SET__HPP_

#include <list.hpp>
#include <algorithm>

using ll = long long;
using namespace std;

template<typename T, bool allow_multiple_equivalent_key = false>
class sorted_set{
public:
    inline constexpr sorted_set(): sz_(0), bucketsz_(0), max_bucketsz_(0), A(nullptr){}
    inline constexpr ~sorted_set(){
        for (int i = 0; i < bucketsz_; i++){
            A[i].~list<T>();
        }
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
        constexpr iterator(sorted_set* const listptr_init, const int bucketid_init, const int bucketidx_init): listptr(listptr_init), bucketid(bucketid_init), bucketidx(bucketidx_init){}

        inline constexpr value_type& operator* () const {check_and_assert_out_of_range(); check_and_assert_end(); return listptr->A[bucketid][bucketidx];}
        inline constexpr value_type* operator->() const {check_and_assert_out_of_range(); check_and_assert_end(); return &listptr->A[bucketid][bucketidx];}

        inline constexpr bool operator==(const iterator &other) const {return bucketid == other.bucketid && bucketidx == other.bucketidx;}
        inline constexpr bool operator!=(const iterator &other) const {return bucketid != other.bucketid || bucketidx != other.bucketidx;}
        inline constexpr bool operator<(const iterator &other) const {return bucketid < other.bucketid ? true : bucketid > other.bucketid ? false : bucketidx < other.bucketidx;}
        inline constexpr bool operator>(const iterator &other) const {return bucketid > other.bucketid ? true : bucketid < other.bucketid ? false : bucketidx > other.bucketidx;}
        inline constexpr bool operator<=(const iterator &other) const {return bucketid < other.bucketid ? true : bucketid > other.bucketid ? false : bucketidx <= other.bucketidx;}
        inline constexpr bool operator>=(const iterator &other) const {return bucketid > other.bucketid ? true : bucketid < other.bucketid ? false : bucketidx >= other.bucketidx;}
       
        inline constexpr iterator& operator++(){
            check_and_assert_end();
            bucketidx++;
            if (bucketidx == listptr->A[bucketid].size()){bucketid++; bucketidx = 0;}
            return *this;
        }
        inline constexpr iterator operator++(int){
            check_and_assert_end();
            iterator temp = *this;
            bucketidx++;
            if (bucketidx == listptr->A[bucketid].size()){bucketid++; bucketidx = 0;}
            return temp;
        }
        inline constexpr iterator& operator--(){
            check_and_assert_begin();
            bucketidx--;
            if (bucketidx < 0){bucketid--; bucketidx = listptr->A[bucketid].size()-1;}
            return *this;
        }
        inline constexpr iterator operator--(int){
            check_and_assert_begin();
            iterator temp = *this;
            bucketidx--;
            if (bucketidx < 0){bucketid--; bucketidx = listptr->A[bucketid].size()-1;}
            return temp;
        }

        inline constexpr iterator& operator+=(int amount){
            if (amount == 0){return *this;}
            if (amount < 0){return this -= -amount;}
            check_and_assert_out_of_range();
            check_and_assert_end();
            while (bucketidx+amount >= listptr->A[bucketid].size()){
                amount -= listptr->A[bucketid].size()-bucketidx;
                bucketid++;
                bucketidx = 0;
#ifdef DEBUG_a1073741824
                if (bucketid > listptr->bucketsz_ || (bucketid == listptr->bucketsz_ && bucketidx > 0)){log_error("IteratorIndexError: index out of range");}
#endif
            }
            bucketidx += amount;
            return *this;
        }
        inline constexpr iterator operator+(int amount) const {
            iterator temp = *this;
            return temp += amount;
        }
        inline constexpr iterator& operator-=(int amount){
            if (amount == 0){return *this;}
            if (amount < 0){return this += -amount;}
            check_and_assert_out_of_range();
            while (bucketidx-amount < 0){
                amount -= bucketidx+1;
                bucketid--;
#ifdef DEBUG_a1073741824
                if (bucketid < 0){log_error("IteratorIndexError: index out of range");}
#endif
                bucketidx = listptr->A[bucketid].size()-1;
            }
            bucketidx -= amount;
            return *this;
        }
        inline constexpr iterator operator-(int amount) const{
            iterator temp = *this;
            return temp -= amount;
        }

        inline constexpr difference_type operator-(const iterator& other) const {
            check_and_assert_out_of_range();
            other.check_and_assert_out_of_range();
            if (*this < other){return -(other - *this);}
            int id = other.bucketid, idx = other.bucketidx, res = 0;
            while (id < bucketid){
                res += listptr->A[id].size()-idx;
                id++;
                idx = 0;
            }
            return res + bucketidx - idx;
        }

        /// @brief イテレーターが指すインデックスを取得する
        inline constexpr int index() const {
            check_and_assert_out_of_range();
            int res = bucketidx;
            for (int i = 0; i < bucketid; i++){res += listptr->A[i].size();}
            return res;
        }
        /// @brief イテレータが指すインデックスを、どのバケットのどの位置かで取得する
        inline constexpr array<int,2> bucketindex() const{
            check_and_assert_out_of_range();
            return {bucketid, bucketidx};
        }

        private:

        /// @brief beginであるかを検出し、そうであればエラー
        inline constexpr void check_and_assert_begin() const {
#ifndef DEBUG_a1073741824
            return;
#else
            if (bucketid == 0 && bucketidx == 0){log_error("IteratorIndexError: No iterator before begin");}
#endif
        }
        /// @brief endであるかを検出し、そうであればエラー
        inline constexpr void check_and_assert_end() const {
#ifndef DEBUG_a1073741824
            return;
#else
            if (bucketid == listptr->bucketsz_ && bucketidx == 0){log_error("IteratorIndexError: No iterator after end");}
#endif
        }
        /// @brief begin以上end以下(endを含む)であるかを検出し、そうでなければエラー
        inline constexpr void check_and_assert_out_of_range() const {
#ifndef DEBUG_a1073741824
            return;
#else
            if ((0 <= bucketid && bucketid < listptr->bucketsz_ && 0 <= bucketidx && bucketidx < listptr->A[bucketid].size()) || (bucketid == listptr->bucketsz_ && bucketidx == 0)){return;}
            else{log_error("IteratorIndexError: index our of range");}
#endif
        }
        
        sorted_set* const listptr;
        int bucketid,bucketidx;
    };

    iterator begin(){return iterator(this,0,0);}
    iterator begin() const {return iterator(this,0,0);}
    iterator end(){return iterator(this,bucketsz_,0);}
    iterator end() const {return iterator(this,bucketsz_,0);}

    iterator lower_bound(const T& key){auto [id,idx] = lower_bound_internal(key); return std::move(iterator(this,id,idx));}
    iterator upper_bound(const T& key){auto [id,idx] = upper_bound_internal(key); return std::move(iterator(this,id,idx));}

    inline constexpr bool contains(const T& key){
        auto [id,idx] = lower_bound_internal(key);
        return id == bucketsz_ ? false : key == A[id][idx];
    }
    inline constexpr iterator add(const T& key){
        auto [id,idx] = lower_bound_internal(key);
        if constexpr (!allow_multiple_equivalent_key){if (id < bucketsz_ && A[id][idx] == key){return iterator(this,id,idx);}}
        if (id == bucketsz_){if (id == 0){append_internal();}else{id--;idx=A[id].size();}}
        A[id].insert(A[id].begin()+idx, key);
        split_bucket(id);
        sz_++;
        return iterator(this,id,idx);
    }
    inline constexpr void discard(const T& key){
        auto [id,idx] = lower_bound_internal(key);
        if (id < bucketsz_ && A[id][idx] == key){
            A[id].erase(A[id].begin()+idx);
            if (A[id].empty()){erase_internal(id);}
            sz_--;
        }
    }
    inline constexpr void discard(const iterator& itr){
        auto [id,idx] = itr.bucketindex();
#ifdef DEBUG_a1073741824
        if (bucketsz_ <= id){
            log_error("IteratorIndexError: Could not erase end iterator");
        }
#endif
        A[id].erase(A[id].begin()+idx);
        if (A[id].empty()){erase_internal(id);}
        sz_--;
    }
    inline constexpr void range_erase(const iterator& start, const iterator& goal){
        if (start == goal){return;}
        if (start > goal){
#ifdef DEBUG_a1073741824
            log_error("IndexError: invalid interval: [start, end) = [", start.index(), ",",  goal.index(), ")");
#endif
            return;
        }
        auto [sid,sidx] = start.bucketindex();
        auto [gid,gidx] = goal.bucketindex();
        if (sid == gid){A[sid].erase(A[sid].begin()+sidx, A[sid].begin()+gidx); return;}
        A[sid].erase(A[sid].begin()+sidx,A[sid].end());
        A[gid].erase(A[gid].begin(),A[gid].begin()+gidx);
        range_erase_internal(sidx == 0 ? sid : sid+1, gid);
    }
    inline constexpr iterator get_kth(int k){
#ifdef DEBUG_a1073741824
        if (k < 0 || k >= sz_){log_error("IndexError: index out of range. current size:", sz_, " target index:", k);}
#endif
        int bucketid = 0;
        while (k >= A[bucketid].size()){k -= A[bucketid].size();bucketid++;}
        return std::move(iterator(this,bucketid,k));
    }

    inline constexpr ll size() const {return sz_;}
    inline constexpr bool empty() const {return sz_ == 0;}

    private:

    inline constexpr array<int,2> lower_bound_internal(const T& key){
        array<int,2> res{0,0};
        if (bucketsz_ == 0 || A[bucketsz_-1].back() < key){res[0] = bucketsz_; res[1] = 0; return res;}
        int ok = bucketsz_-1, ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[mid].back() >= key){ok = mid;}else{ng = mid;}}
        res[0] = ok;
        ok = A[res[0]].size()-1; ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[res[0]][mid] >= key){ok = mid;}else{ng = mid;}}
        res[1] = ok;
        return std::move(res);
    }
    inline constexpr array<int,2> upper_bound_internal(const T& key){
        array<int,2> res{0,0};
        if (bucketsz_ == 0 || A[bucketsz_-1].back() <= key){res[0] = bucketsz_; res[1] = 0; return res;}
        int ok = bucketsz_-1, ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[mid].back() > key){ok = mid;}else{ng = mid;}}
        res[0] = ok;
        ok = A[res[0]].size()-1; ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[res[0]][mid] > key){ok = mid;}else{ng = mid;}}
        res[1] = ok;
        return std::move(res);
    }
    inline constexpr void extend_to_internal(int new_sz){list<T>* C = static_cast<list<T>*>(::operator new(sizeof(list<T>)*new_sz)); memcpy(static_cast<void*>(C), A, sizeof(list<T>)*bucketsz_); max_bucketsz_ = new_sz; ::operator delete(A); A = C;}
    inline constexpr void append_internal(){if (bucketsz_ < max_bucketsz_){new(&A[bucketsz_]) list<T>(); bucketsz_++; return;} extend_to_internal(max_bucketsz_ <= 1 ? 2 : max_bucketsz_+(max_bucketsz_>>1)); new(&A[bucketsz_]) list<T>();bucketsz_++;}
    inline constexpr void insert_internal(int idx){if (bucketsz_ == max_bucketsz_){extend_to_internal(max_bucketsz_ <= 1 ? 2 : max_bucketsz_+(max_bucketsz_>>1));} memmove(static_cast<void*>(A+idx+1), A+idx, sizeof(list<T>)*(bucketsz_-idx)); new(A+idx) list<T>(); bucketsz_++;}
    inline constexpr void erase_internal(int idx){A[idx].~list<T>(); if (idx < bucketsz_-1){memmove(static_cast<void*>(A+idx),A+idx+1, sizeof(list<T>)*(bucketsz_-idx-1));} bucketsz_--;}
    inline constexpr void range_erase_internal(int l, int r){if (l >= r){return;} for (int i = l; i < r; i++){A[i].~list<T>();} if (r < bucketsz_){memmove(A+l, A+r, sizeof(list<T>)*(bucketsz_-r));} bucketsz_ -= r-l;}
    inline constexpr bool split_bucket(int bucketid){
        if (A[bucketid].size() <= 2*B){return false;}
        insert_internal(bucketid+1);
        A[bucketid+1].reserve(B*11/10);
        memcpy(static_cast<void*>(A[bucketid+1].data()), A[bucketid].data()+B+1, sizeof(T)*B);
        A[bucketid].changesize(B+1);
        A[bucketid+1].changesize(B);
        return true;
    }

    static constexpr int B = 768;
    list<T>* A;
    int sz_;
    int bucketsz_;
    int max_bucketsz_;
};

#endif /* SORTED_SET__HPP_ */