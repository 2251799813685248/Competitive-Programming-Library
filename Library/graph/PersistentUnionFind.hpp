#pragma once
#ifndef PERSISTENT_UNION_FIND_HPP_
#define PERSISTENT_UNION_FIND_HPP_

#include <list.hpp>
#include <PersistentArray.hpp>

namespace a1073741824{

//UnionFind.hpp
/// @brief UnionFind木
struct PersistentUnionFind{
    PersistentArray<int> A;//根でないとき、どう辿れば根になるか(すでに根なら-1×(要素数))
    int groups;//連結成分数


    PersistentUnionFind(){}
    /// @brief 頂点番号が0,1,2...N-1のUnionFind木を構築する。全部同一の状態で初期化される
    /// @param N 頂点数の上限
    PersistentUnionFind(const int N): A(N,-1), groups(N){}

    /// @brief nodeの親を見つける
    /// @param node 
    /// @return root
    inline int findroot(int node) const {
        while (A.get(node) >= 0){
            node = A.get(node);
        }
        return node;
    }

    /// @brief  二つのノードが同じグループであるかを返す
    /// @param node1 
    /// @param node2 
    /// @return true/false
    bool same_group(int node1, int node2){
        return findroot(node1) == findroot(node2);
    }

    /// @brief node1とnode2を含む2つのグループを合成する。すでに同じなら何もしない。合成後の根が返される。
    /// @param node1 
    /// @param node2 
    int merge(int node1, int node2){
        int root1 = findroot(node1);
        int root2 = findroot(node2);

        if (root1 == root2){
            return root1;
        }

        groups--;
        
        if (-A.get(root1) > -A.get(root2)){
            A.write(root1, A.get(root1)+A.get(root2));
            A.write(root2, root1);
            return root1;
        }
        else{
            A.write(root2, A.get(root1)+A.get(root2));
            A.write(root1, root2);
            return root2;
        }
    }

    PersistentUnionFind clone(){
        PersistentUnionFind res;
        res.groups = groups;
        res.A = A.clone();
        return res;
    }

};

}

#endif /* PERSISTENT_UNION_FIND_HPP_ */