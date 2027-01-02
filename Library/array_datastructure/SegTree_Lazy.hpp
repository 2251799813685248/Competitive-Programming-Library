#pragma once
#ifndef SEG_TREE__LAZY_HPP_
#define SEG_TREE__LAZY_HPP_

#include <cassert>
#include <bit>
#include <functional>
#include <list.hpp>
#include <cmath>
#include <algorithm>

namespace a1073741824{

/// @brief 抽象化遅延セグメントツリー
/// @attention コンストラクタ1 LazySegTree(配列)
/// @attention コンストラクタ2 LazySegTree(長さ, 初期値)
/// @tparam T セグ木の各ノードに載せる情報をまとめた構造体の型
/// @tparam F 更新に使う変数をまとめた構造体の型(アフィン変換なら、aとbを持つ構造体など)
/// @tparam e セグ木に載っているものの単位元
/// @tparam op 各ノードに載ってる構造体に対する二項演算をする関数(min,max,sumなど)
/// @tparam mapping 更新を行うとどうなるか？(アフィン変換ならx -> ax+b)
/// @tparam composition mappingを合成した結果(ax+bのあとにcx+dを作用させると実質acx+bc+dになるなど)
/// @tparam id mappingの恒等写像版(アフィン変換ならx -> 1x+0など)
template<typename T, typename F, T e, auto op, auto mapping, auto composition, F id>
struct LazySegTree{
    static_assert(std::is_convertible_v<decltype(op), std::function<T(T, T)>>, "op must work as S(T, T)");
    static_assert(std::is_convertible_v<decltype(mapping), std::function<T(F, T)>>, "mapping must work as T(F, T)");
    static_assert(std::is_convertible_v<decltype(composition), std::function<F(F, F)>>, "composition must work as F(F, F)");
    
    int H;//セグ木の高さ-1  2^Hが最下段の個数

    T* tree_T = nullptr; //セグ木本体(T)
    F* tree_F = nullptr; //セグ木本体(F)
    bool* is_id = nullptr;

    int max_capacity;
    int lazy_node[60];
    int lazy_node_back = 0; //lazy_nodeの最後尾の一個次の位置

    LazySegTree(){
        max_capacity = 0;
    }
    /// @brief N個のIで初期化
    /// @param I 載せたい構造体
    /// @param N 載せた個数
    /// @param eee 載せたものの単位元(sumなら0, maxなら-infなど)
    /// @param op 各ノードに載ってる構造体に対する二項演算をする関数(min,max,sumなど)
    /// @param m 更新を行うとどうなるか？(アフィン変換ならx -> ax+b)
    /// @param c mを合成した結果((u,v)でu(v())の結果を返すものとする)(ax+bのあとにcx+dを作用させると実質acx+bc+dになるなど)
    /// @param ididid mの恒等写像版(アフィン変換ならx -> 1x+0)
    LazySegTree(int N, T I){
        max_capacity = N;

        if (N == 0){return;}

        //セグ木のサイズを決定
        H = std::bit_width(std::bit_ceil<uint>(max_capacity))-1;

        //セグ木に実際に乗せるlistを構築
        tree_T = new T[1<<(H+1)];
        tree_T[0] = e;
        tree_F = new F[1<<H];
        std::fill(tree_F, tree_F+(1<<H), id);
        is_id = new bool[1<<H];
        std::fill(is_id, is_id+(1<<H), true);
        for (int i = 0; i < max_capacity; i++){
            tree_T[i+(1<<H)] = I;
        }
        for (int i = max_capacity; i < (1<<H); i++){
            tree_T[i+(1<<H)] = e;
        }
        for (int i = (1<<H)-1; i >= 1; i--){
            tree_T[i] = op(tree_T[2*i], tree_T[2*i+1]);
        }
    }
    /// @brief list Aで初期化
    /// @param I 載せたい構造体
    /// @param N 載せた個数
    /// @param eee 載せたものの単位元(sumなら0, maxなら-infなど)
    /// @param op 各ノードに載ってる構造体に対する二項演算をする関数(min,max,sumなど)
    /// @param m 更新を行うとどうなるか？(アフィン変換ならx -> ax+b)
    /// @param c mを合成した結果((u,v)でu(v())の結果を返すものとする)(ax+bのあとにcx+dを作用させると実質acx+bc+dになるなど)
    /// @param ididid mの恒等写像版(アフィン変換ならx -> 1x+0)
    LazySegTree(const list<T> &A){
        max_capacity = A.size();

        if (A.empty()){return;}

        //セグ木のサイズを決定
        H = std::bit_width(std::bit_ceil<uint>(max_capacity))-1;

        //セグ木に実際に乗せるlistを構築
        tree_T = new T[1<<(H+1)];
        tree_T[0] = e;
        tree_F = new F[1<<H];
        std::fill(tree_F, tree_F+(1<<H), id);
        is_id = new bool[1<<H];
        std::fill(is_id, is_id+(1<<H), true);
        for (int i = 0, sz = max_capacity; i < sz; i++){
            tree_T[i+(1<<H)] = A[i];
        }
        for (int i = max_capacity; i < (1<<H); i++){
            tree_T[i+(1<<H)] = e;
        }
        for (int i = (1<<H)-1; i >= 1; i--){
            tree_T[i] = op(tree_T[2*i], tree_T[2*i+1]);
        }
    }
    ~LazySegTree(){
        delete[] tree_T;
        delete[] tree_F;
        delete[] is_id;
    }

    inline constexpr int get_left(uint index_on_tree){
        return (1<<(H+1-std::bit_width<uint>(index_on_tree)))*(index_on_tree-std::bit_floor<uint>(index_on_tree));
    }
    inline constexpr int get_right(uint index_on_tree){
        return (1<<(H+1-std::bit_width<uint>(index_on_tree)))*(1+index_on_tree-std::bit_floor<uint>(index_on_tree));
    }

    /// @brief 遅延情報の伝播を行う
    inline constexpr void propagate(const int index_on_tree){
        if (index_on_tree >= (1<<H)){return;}
        if (is_id[index_on_tree]){return;}
        tree_T[2*index_on_tree] = mapping(tree_F[index_on_tree], tree_T[2*index_on_tree]);
        tree_T[2*index_on_tree+1] = mapping(tree_F[index_on_tree], tree_T[2*index_on_tree+1]);
        
        if ((index_on_tree<<1) < (1<<H)){
            tree_F[2*index_on_tree] = composition(tree_F[index_on_tree], tree_F[2*index_on_tree]);
            tree_F[2*index_on_tree+1] = composition(tree_F[index_on_tree], tree_F[2*index_on_tree+1]);
            is_id[2*index_on_tree] = false;
            is_id[2*index_on_tree+1] = false;
        }
        
        tree_F[index_on_tree] = id;
        is_id[index_on_tree] = true;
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
    T range_get(int L, int R){
#ifdef DEBUG_a1073741824
        if (L > max_capacity || L < 0 || R > max_capacity || R < 0){
            assert(false);
        }
#endif
        if (L >= R){return e;}
        int Lstart = L+(1<<H);
        int Rstart = R+(1<<H);
        int lm = Lstart >> (__builtin_ctz(Lstart)+1);
        int rm = Rstart >> (__builtin_ctz(Rstart)+1);
        while (Lstart < Rstart){
            if (Rstart <= rm){
                lazy_node[lazy_node_back] = Rstart;
                lazy_node_back++;
            }
            if (Lstart <= lm){
                lazy_node[lazy_node_back] = Lstart;
                lazy_node_back++;
            }
            Lstart >>= 1;
            Rstart >>= 1;
        }
        while (Lstart){
            lazy_node[lazy_node_back] = Lstart;
            lazy_node_back++;
            Lstart >>=1;
        }
        while(lazy_node_back--){
            propagate(lazy_node[lazy_node_back]);
        }
        lazy_node_back = 0;
        T ret = e;
        for_each_range_node(L, R, [&](int idx){ret = op(ret, tree_T[idx]);});
        return ret;
    }

    T get_all(){if (max_capacity == 0){return e;} return tree_T[1];}

    /// @brief 区間[L,R)に対してFをmappingする。
    /// @param L 左端(左端を含む)
    /// @param R 右端(右端を含まない)
    /// @param F 適用する写像(アフィン変換ならaとbを持った構造体など)
    void range_update(int L, int R, const F &FFF){
#ifdef DEBUG_a1073741824
        if (L > max_capacity || L < 0 || R > max_capacity || R < 0){
            assert(false);
        }
#endif
        if (L >= R){return;}
        int Lstart = L+(1<<H);
        int Rstart = R+(1<<H);
        int lm = Lstart >> (__builtin_ctz(Lstart)+1);
        int rm = Rstart >> (__builtin_ctz(Rstart)+1);
        while (Lstart < Rstart){
            if (Rstart <= rm){
                lazy_node[lazy_node_back] = Rstart;
                lazy_node_back++;
            }
            if (Lstart <= lm){
                lazy_node[lazy_node_back] = Lstart;
                lazy_node_back++;
            }
            Lstart >>= 1;
            Rstart >>= 1;
        }
        while (Lstart){
            lazy_node[lazy_node_back] = Lstart;
            lazy_node_back++;
            Lstart >>=1;
        }
        int lazy_node_back2 = lazy_node_back;
        while(lazy_node_back2--){
            propagate(lazy_node[lazy_node_back2]);
        }
        const int base = 1 << H;
        for_each_range_node(L, R, [&](int idx){tree_T[idx] = mapping(FFF, tree_T[idx]); if (idx < base){tree_F[idx] = composition(FFF, tree_F[idx]); is_id[idx] = false;}});
        for (int i = 0; i < lazy_node_back; i++){
            int idx = lazy_node[i];
            if (idx>>H){continue;}
            tree_T[idx] = op(tree_T[2*idx], tree_T[2*idx+1]);
        }
        lazy_node_back = 0;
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
        int ctz_init = L == 0 ? H : __builtin_ctz(L);
        for (int i = H; i > ctz_init; i--){
            propagate(((1<<H)+L)>>i);
        }
        while (true){
            int ctz = L == 0 ? H : __builtin_ctz(L);
            if (!G(op(current_result, tree_T[((1<<H)+L)>>ctz]))){
                if (get_right(((1<<H)+L)>>ctz) == (1<<H)){
                    return 2147483647;
                }
                current_result = op(current_result, tree_T[((1<<H)+L)>>ctz]);
                L = get_right(((1<<H)+L)>>ctz);
                continue;
            }
            propagate(((1<<H)+L)>>ctz);
            for (int i = ctz-1; i >= 0; i--){
                propagate(((1<<H)+L)>>i);
                if (!G(op(current_result, tree_T[((1<<H)+L)>>i]))){
                    current_result = op(current_result, tree_T[((1<<H)+L)>>i]);
                    L = get_right(((1<<H)+L)>>i);
                    continue;
                }
            }
            break;
        }
        return L+1 <= max_capacity ? L+1 : 2147483647;
    }
    /// @brief 右端をRに固定したとき、G(T.range_get(t, R))がtrueになる最大のt(0 <= t <= R)を返す。もしなければ-INF-1(=-2147483647)が返ってくる。
    /// @note 判定関数Gは、区間を広げていったときにfalse,false,false,...false,true,true,true...のように、falseが続いた後にtrueが続くものでなければならない。 
    /// @param L 左端
    /// @param G 判定関数...boolを返す。引数としてTを受け取るが、これはT.range_get(t, R)が入り、これに関する条件式を自分で関数内に記述することで、このようなtの最小が求まる。
    int max_left(int R, const std::function<bool(T)> &G){
#ifdef DEBUG_a1073741824
        if (R > max_capacity || R < 0){assert(false);}
#endif
        if (R == 0){return -2147483648;}
        T current_result = e;
        if (G(current_result)){return R;}
        R--;
        int cto_init = __builtin_ctz(~R);
        for (int i = H; i > cto_init; i--){
            propagate(((1<<H)+R)>>i);
        }
        while (true){
            int cto = __builtin_ctz(~R);
            if (!G(op(current_result, tree_T[((1<<H)+R)>>cto]))){
                if (get_left(((1<<H)+R)>>cto) == 0){
                    return -2147483648;
                }
                current_result = op(current_result, tree_T[((1<<H)+R)>>cto]);
                R = get_left(((1<<H)+R)>>cto)-1;
                continue;
            }
            propagate(((1<<H)+R)>>cto);
            for (int i = cto-1; i >= 0; i--){
                propagate(((1<<H)+R)>>i);
                if (!G(op(current_result, tree_T[((1<<H)+R)>>i]))){
                    current_result = op(current_result, tree_T[((1<<H)+R)>>i]);
                    R = get_left(((1<<H)+R)>>i)-1;
                    continue;
                }
            }
            break;
        }
        return R;
    }

    inline T operator[](const int t){
        return range_get(t,t+1);
    }
    inline constexpr long long size() const {
        return max_capacity;
    }
};

}
#endif /* SEG_TREE__LAZY_HPP_ */
