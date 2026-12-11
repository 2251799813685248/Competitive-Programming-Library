#ifndef SORTED_MAP__HPP_
#define SORTED_MAP__HPP_

#include <list.hpp>
#include <algorithm>

using ll = long long;
using namespace std;

template<typename T, typename U>
class sorted_map{
private:
    struct key_value_type{
        T key;
        U value;
    };
    using bucket_type = list<key_value_type>;
public:
    sorted_map(): sz_(0), bucketsz_(0), max_bucketsz_(0), A(nullptr){}
    inline constexpr ~sorted_map(){
        for (int i = 0; i < bucketsz_; i++){
            A[i].~bucket_type();
        }
        ::operator delete(A);
    }

    class iterator{
        public:
        using difference_type = ll;
        using value_type = key_value_type;
        using pointer = key_value_type*;
        using reference = key_value_type&;
        using iterator_category = std::random_access_iterator_tag;
        
        iterator() = delete;
        constexpr iterator(sorted_map* const listptr_init, const int bucketid_init, const int bucketidx_init): listptr(listptr_init), bucketid(bucketid_init), bucketidx(bucketidx_init){}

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
        
        sorted_map* const listptr;
        int bucketid,bucketidx;
    };

    inline constexpr iterator begin(){return iterator(this,0,0);}
    inline constexpr iterator begin() const {return iterator(this,0,0);}
    inline constexpr iterator end(){return iterator(this,bucketsz_,0);}
    inline constexpr iterator end() const {return iterator(this,bucketsz_,0);}

    inline constexpr iterator lower_bound(const T& key){auto [id,idx] = lower_bound_internal(key); return std::move(iterator(this,id,idx));}
    inline constexpr iterator upper_bound(const T& key){auto [id,idx] = upper_bound_internal(key); return std::move(iterator(this,id,idx));}

    inline constexpr bool contains(const T& key){
        auto [id,idx] = lower_bound_internal(key);
        return id == bucketsz_ ? false : key == A[id][idx].key;
    }
    inline constexpr iterator add(const T& key, const U& val){
        auto [id,idx] = lower_bound_internal(key);
        if (id < bucketsz_ && A[id][idx].key == key){A[id][idx].value = val; return iterator(this,id,idx);}
        return insert_new(id, idx, {key, val});
    }
    inline constexpr U& operator[](const T& key){
        auto [id,idx] = lower_bound_internal(key);
        if (id < bucketsz_ && A[id][idx].key == key){return A[id][idx].value;}
        return insert_new(id, idx, {key, U()})->value;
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
        int erased = goal-start;
        if (sid == gid){A[sid].erase(A[sid].begin()+sidx, A[sid].begin()+gidx); sz_ -= erased; return;}
        A[sid].erase(A[sid].begin()+sidx,A[sid].end());
        if (gidx != 0){A[gid].erase(A[gid].begin(),A[gid].begin()+gidx);}
        range_erase_internal(sidx == 0 ? sid : sid+1, gid);
        sz_ -= erased;
    }
    inline constexpr iterator get_kth(int k){
#ifdef DEBUG_a1073741824
        if (k < 0 || k >= sz_){log_error("IndexError: index out of range. current size:", sz_, " target index:", k);}
#endif
        int bucketid = 0, l = k;
        while (k >= A[bucketid].size()){k -= A[bucketid].size();bucketid++;}
        return std::move(iterator(this,bucketid,k));
    }

    inline constexpr ll size() const {return sz_;}
    inline constexpr bool empty() const {return sz_ == 0;}

    private:

    inline constexpr iterator insert_new(int id, int idx, const key_value_type& kv){
        if (id == bucketsz_){
            if (id == 0){
                bucket_type first;
                first.append(kv);
                insert_bucket(0, std::move(first));
                ++sz_;
                return begin();
            }
            --id;
            idx = A[id].size();
        }
        if (A[id].size() == 2*B){
            split_bucket(id);
            if (idx > B){
                ++id;
                idx -= B;
            }
        }
        A[id].insert(A[id].begin()+idx, kv);
        ++sz_;
        return iterator(this, id, idx);
    }
    inline constexpr array<int,2> lower_bound_internal(const T& key){
        array<int,2> res{0,0};
        if (bucketsz_ == 0 || A[bucketsz_-1].back().key < key){res[0] = bucketsz_; res[1] = 0; return res;}
        int ok = bucketsz_-1, ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[mid].back().key >= key){ok = mid;}else{ng = mid;}}
        res[0] = ok;
        const auto* entries = A[res[0]].data();
        ok = A[res[0]].size()-1; ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (entries[mid].key >= key){ok = mid;}else{ng = mid;}}
        res[1] = ok;
        return std::move(res);
    }
    inline constexpr array<int,2> upper_bound_internal(const T& key){
        array<int,2> res{0,0};
        if (bucketsz_ == 0 || A[bucketsz_-1].back().key <= key){res[0] = bucketsz_; res[1] = 0; return res;}
        int ok = bucketsz_-1, ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[mid].back().key > key){ok = mid;}else{ng = mid;}}
        res[0] = ok;
        ok = A[res[0]].size()-1; ng = -1;
        while (ok-ng>1){int mid = (ok+ng+1)/2; if (A[res[0]][mid].key > key){ok = mid;}else{ng = mid;}}
        res[1] = ok;
        return std::move(res);
    }
    inline constexpr void extend_to_internal(int new_sz){
        auto* replacement = static_cast<bucket_type*>(::operator new(sizeof(bucket_type)*new_sz));
        for (int i = 0; i < bucketsz_; ++i){
            new(&replacement[i]) bucket_type(std::move(A[i]));
            A[i].~bucket_type();
        }
        ::operator delete(A);
        A = replacement;
        max_bucketsz_ = new_sz;
    }
    inline constexpr void insert_bucket(int idx, bucket_type&& bucket){
        if (bucketsz_ == max_bucketsz_){
            extend_to_internal(max_bucketsz_ <= 1 ? 2 : max_bucketsz_+(max_bucketsz_>>1));
        }
        for (int i = bucketsz_; i > idx; --i){
            new(&A[i]) bucket_type(std::move(A[i-1]));
            A[i-1].~bucket_type();
        }
        new(&A[idx]) bucket_type(std::move(bucket));
        ++bucketsz_;
    }
    inline constexpr void erase_internal(int idx){range_erase_internal(idx, idx+1);}
    inline constexpr void range_erase_internal(int l, int r){
        if (l >= r){return;}
        for (int i = l; i < r; ++i){A[i].~bucket_type();}
        for (int i = r; i < bucketsz_; ++i){
            new(&A[i-r+l]) bucket_type(std::move(A[i]));
            A[i].~bucket_type();
        }
        bucketsz_ -= r-l;
    }
    inline constexpr void split_bucket(int id){
        bucket_type right;
        right.reserve(B*11/10);
        auto* middle = A[id].data()+B;
        if constexpr (std::is_trivially_copyable_v<key_value_type> && std::is_trivially_copy_constructible_v<key_value_type>){
            std::memcpy(right.data(), middle, sizeof(key_value_type)*B);
            right.changesize(B);
        }else{
            for (int i = 0; i < B; ++i){right.append(middle[i]);}
        }
        insert_bucket(id+1, std::move(right));
        A[id].erase(A[id].begin()+B, A[id].end());
    }

    static constexpr int B = 256;
    bucket_type* A;
    int sz_;
    int bucketsz_;
    int max_bucketsz_;
};

#endif /* SORTED_MAP__HPP_ */