#pragma once
#ifndef SEG_TREE_HPP_
#define SEG_TREE_HPP_

#include <bit>
#include <functional>
#include <iostream>
#include <list.hpp>
#include <cmath>
#include <algorithm>
#include <cassert>


namespace a1073741824{

/// @brief 抽象化セグメントツリー
/// @note コンストラクタ1 SegTree(配列)
/// @note コンストラクタ2 SegTree(長さ, 初期値)
/// @tparam T セグ木の各ノードに載せる情報をまとめた構造体の型
/// @tparam e 単位元
/// @tparam 二項演算関数
template<typename T, T e, auto op>
struct SegTree{
    static_assert(std::is_convertible_v<decltype(op), std::function<T(T, T)>>, "op must work as S(T, T)");
    
    int H;//セグ木の高さ-1  2^Hが最下段の個数

    T* tree; //セグ木本体
    int max_capacity;

    SegTree(){
        max_capacity = 0;
    }
    /// @brief N個のIで初期化
    /// @param I 載せたい構造体
    /// @param N 載せた個数
    /// @param eee 載せたものの単位元(sumなら0, maxなら-infなど)
    /// @param op 各ノードに載ってる構造体に対する二項演算をする関数(min,max,sumなど)
    SegTree(int N, T I){
        max_capacity = N;

        if (N == 0){return;}

        //セグ木のサイズを決定
        H = std::bit_width(std::bit_ceil<uint>(max_capacity))-1;

        //セグ木に実際に乗せるlistを構築
        tree = new T[1<<(H+1)];
        tree[0] = e;
        for (int i = 0; i < N; i++){
            tree[i+(1<<H)] = I;
        }
        for (int i = N; i < (1<<H); i++){
            tree[i+(1<<H)] = e;
        }
        for (int i = (1<<H)-1; i >= 1; i--){
            tree[i] = op(tree[2*i], tree[2*i+1]);
        }
    }
    /// @brief list Aで初期化
    /// @param I 載せたい構造体
    /// @param eee 載せたものの単位元(sumなら0, maxなら-infなど)
    /// @param op 各ノードに載ってる構造体に対する二項演算をする関数(min,max,sumなど)
    SegTree(const list<T> &A){
        max_capacity = A.size();

        if (max_capacity == 0){return;}

        //セグ木のサイズを決定
        H = std::bit_width(std::bit_ceil<uint>(max_capacity))-1;

        //セグ木に実際に乗せるlistを構築
        tree = new T[1<<(H+1)];
        tree[0] = e;
        for (int i = 0; i < max_capacity; i++){
            tree[i+(1<<H)] = A[i];
        }
        for (int i = max_capacity; i < (1<<H); i++){
            tree[i+(1<<H)] = e;
        }
        for (int i = (1<<H)-1; i >= 1; i--){
            tree[i] = op(tree[2*i], tree[2*i+1]);
        }
    }

    inline constexpr int get_left(uint index_on_tree){
        return (1<<(H+1-std::bit_width<uint>(index_on_tree)))*(index_on_tree-std::bit_floor<uint>(index_on_tree));
    }
    inline constexpr int get_right(uint index_on_tree){
        return (1<<(H+1-std::bit_width<uint>(index_on_tree)))*(1+index_on_tree-std::bit_floor<uint>(index_on_tree));
    }  

    /// @brief 指定した範囲をセグ木のノードに分解し、それぞれのインデックスがLからRの順に向かって列挙され、指定した関数に渡されて実行される。
    template<class Visitor> void for_each_range_node(int L, int R, Visitor visit)const{
        int leaf = L+(1<<H);
        const uint length = R-L;
        if (std::has_single_bit(length) && (L&(length-1)) == 0) {
            visit(leaf>>std::countr_zero(length));
            return;
        }

        // L と R-1 が初めて分かれる節の中央で区間を分ける。
        const uint split_bit = std::bit_floor(static_cast<uint>(L^(R-1)));
        const int mid = (R-1)&~(split_bit-1);

        // 左側は小さいブロックから、右側は大きいブロックから辿ると、
        // 両方とも区間の左から右の順に列挙できる。
        for (uint remaining = mid-L; remaining; remaining &= remaining-1) {
            const int level = std::countr_zero(remaining);
            visit(leaf >> level);
            leaf += remaining&-remaining;
        }
        for (uint remaining = R-mid; remaining;) {
            const int level = std::bit_width(remaining) - 1;
            const int block = 1 << level;
            visit(leaf >> level);
            leaf += block;
            remaining -= block;
        }
    }

    /// @brief 区間[L,R)において、集計を行う。
    /// @param L 左端(左端を含む)
    /// @param R 右端(右端を含まない)
    /// @return [L,R)での集計結果
    T range_get(const int L, const int R){
#ifdef DEBUG_a1073741824
        if (L > max_capacity || L < 0 || R > max_capacity || R < 0){
            assert(false);
        }
#endif
        if (L >= R){
            return e;
        }
        T ret = e;
        for_each_range_node(L, R, [&](int idx){ret = op(ret, tree[idx]);});
        return ret;

    }

    /// @brief index tが指す要素を取得する。変更はできない
    /// @param t 
    /// @return 要素
    T get(const int t) const{
#ifdef DEBUG_a1073741824
        if (t >= max_capacity || t < 0){
            assert(false);
        }
#endif
        return tree[t+(1<<H)];
    }

    T get_all(){if (max_capacity == 0){return e;} return tree[1];}

    /// @brief index tが指す要素をvalに置換する。
    /// @param t 置換対象のindex
    /// @param val 置換後の値
    void pointwise_update(const int t, const T &val){
#ifdef DEBUG_a1073741824
        if (t >= max_capacity || t < 0){
            assert(false);
        }
#endif
        int start_index = t + (1<<H);
        tree[start_index] = val;
        start_index >>= 1;
        while (start_index){
            tree[start_index] = op(tree[2*start_index],tree[2*start_index+1]);
            start_index >>= 1;
        }
    }

    /// @brief 左端をLに固定したとき、G(T.range_get(L, t))がtrueになる最小のt(L <= t <= max_capacity)を返す。もしなければINF(=2147483647)が返ってくる。
    /// @note 判定関数Gは、区間を広げていったときにfalse,false,false,...false,true,true,true...のように、falseが続いた後にtrueが続くものでなければならない。 
    /// @param L 左端
    /// @param G 判定関数...boolを返す。引数としてTを受け取るが、これはT.range_get(L, t)が入り、これに関する条件式を自分で関数内に記述することで、このようなtの最小が求まる。
    int min_right(int L, const std::function<bool(T)> &G){
#ifdef DEBUG_a1073741824
        if (L >= max_capacity || L < 0){assert(false);}
#endif
        T current_result = e;
        if (G(current_result)){return L;}
        while (true){
            int ctz = L == 0 ? H : __builtin_ctz(L);
            if (!G(op(current_result, tree[((1<<H)+L)>>ctz]))){
                if (get_right(((1<<H)+L)>>ctz) == (1<<H)){return 2147483647;}
                current_result = op(current_result, tree[((1<<H)+L)>>ctz]);
                L = get_right(((1<<H)+L)>>ctz);
                continue;
            }
            for (int i = ctz-1; i >= 0; i--){
                if (!G(op(current_result, tree[((1<<H)+L)>>i]))){
                    current_result = op(current_result, tree[((1<<H)+L)>>i]);
                    L = get_right(((1<<H)+L)>>i);
                    continue;
                }
            }
            break;
        }
        return L+1 <= max_capacity ? L+1 : 2147483647;
    }
    /// @brief 右端をRに固定したとき、G(T.range_get(t, R))がtrueになる最大のt(0 <= t <= R)を返す。もしなければ-INF-1(=-2147483648)が返ってくる。
    /// @note 判定関数Gは、区間を広げていったときにfalse,false,false,...false,true,true,true...のように、falseが続いた後にtrueが続くものでなければならない。
    /// @param R 右端 
    /// @param G 判定関数...boolを返す。引数としてTを受け取るが、これはT.range_get(t, R)が入り、これに関する条件式を自分で関数内に記述することで、このようなtの最大が求まる。
    int max_left(int R, const std::function<bool(T)> &G){
#ifdef DEBUG_a1073741824
        if (R > max_capacity || R < 0){assert(false);}
#endif
        if (R == 0){return -2147483648;}
        T current_result = e;
        if (G(current_result)){return R;}
        R--;
        while (true){
            int cto = __builtin_ctz(~R);//cto...count trailing one
            if (!G(op(current_result, tree[((1<<H)+R)>>cto]))){
                if (get_left(((1<<H)+R)>>cto) == 0){return -2147483648;}
                current_result = op(current_result, tree[((1<<H)+R)>>cto]);
                R = get_left(((1<<H)+R)>>cto)-1;
                continue;
            }
            for (int i = cto-1; i >= 0; i--){
                if (!G(op(current_result, tree[((1<<H)+R)>>i]))){
                    current_result = op(current_result, tree[((1<<H)+R)>>i]);
                    R = get_left(((1<<H)+R)>>i)-1;
                    continue;
                }
            }
            break;
        }
        return R;
    }

    inline T operator[](const int t)const{
        return get(t);
    }
    inline constexpr ll size() const {
        return max_capacity;
    }
};


}

#endif /* SEG_TREE_HPP_ */
