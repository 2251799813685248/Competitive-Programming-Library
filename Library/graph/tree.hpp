#pragma once
#ifndef TREE__HPP_
#define TREE__HPP_

#include <error_output.hpp>
#include <algorithm>
#include <array.hpp>
#include <cassert>
#include <functional>
#include <utility>
#include <list.hpp>
#include <deque2.hpp>
#include <graph.hpp>

namespace a1073741824{

using pii = array<int,2>;


struct NoWeightTree : public NoWeightGraph{
    NoWeightTree(int vertex_num = 0): NoWeightGraph(vertex_num){E2.reserve(vertex_num-1);};
    
    void add_directed_edge(int u, int v) = delete;
    void add_undirected_edge(int u, int v) = delete;
    void resize(int new_size) = delete;

    void add_edge(int u, int v){
        if (M == N-1){
            log_error<true>("Tree must have exactly N-1 edges.");
        }
        E[u].append({v,M});
        E[v].append({u,M});
        E2.append({u,v,M});
        M++;
    }

    //{直径(辺の個数), 端点1, 端点2}が返される。
    array<int, 3> diameter_length(){
        array<int, 3> res;
        auto d = BFS_distance_array({0});
        int M = -1, Midx = -1;
        for (int i = 0; i < N; i++){
            if (d[i] > M){
                M = d[i];
                Midx = i;
            }
        }
        res[1] = Midx;
        d = BFS_distance_array({Midx});
        M = -1;
        Midx = -1;
        for (int i = 0; i < N; i++){
            if (d[i] > M){
                M = d[i];
                Midx = i;
            }
        }
        res[2] = Midx;
        res[0] = M;
        return res;
    }
    list<int> diameter_path(){
        auto d = BFS_distance_array({0});
        int M = -1, Midx = -1;
        for (int i = 0; i < N; i++){
            if (d[i] > M){
                M = d[i];
                Midx = i;
            }
        }
        auto e = BFS_path_construction_info({Midx});
        M = -1;
        Midx = -1;
        for (int i = 0; i < N; i++){
            if (e[i][0] > M){
                M = e[i][0];
                Midx = i;
            }
        }
        return path(Midx, e);
    }

    



};


/// @brief 与えられた木の重心を1つ見つける 
template<typename INT> int tree_centroid(int N, const list<list<INT>>& E){
    if (N == 1){return 1;}
    list<bool> used(N+1, 0);
    list<int> subtreesize(N+1, 0);
    deque2<int> st;
    st.append(~1);
    st.append(1);
    used[1] = true;
    while (!st.empty()){
        int n = st.pop();
        if (n < 0){
            n = ~n;
            subtreesize[n] = 1;
            bool is_centroid = true;
            for (INT w : E[n]){
                if (subtreesize[w] > N/2){is_centroid = false;}
                subtreesize[n] += subtreesize[w];
            }
            if (is_centroid && N-subtreesize[n] <= N/2){return n;}
            continue;
        }
        for (INT w : E[n]){
            if (used[w]){continue;}
            used[w] = true;
            st.append(~w);
            st.append(w);
        }
    }
    assert(false);
    return -1;
}

/// @brief 与えられた木を指定した頂点で分解する。{{頂点数, 根(分解した頂点のすぐ隣の頂点)}, 隣接頂点リスト}の形で返ってくる
template<typename INT> list<std::pair<std::pair<int, int>, list<list<INT>>>> tree_decomposition(int N, const list<list<INT>>& E, int centroid){
    list<std::pair<std::pair<int, int>, list<list<INT>>>> res;
    list<bool> used(N+1, 0);
    deque2<int> st;
    used[centroid] = true;
    for (INT subtreeroot : E[centroid]){
        int subtreesize = 1;
        list<pii> edges;
        list<int> vertex_list;
        st.append(subtreeroot);
        used[subtreeroot] = 1;
        vertex_list.append(-2147483647);
        vertex_list.append(subtreeroot);
        while (!st.empty()){
            int n = st.pop();
            for (INT w : E[n]){
                if (used[w]){continue;}
                subtreesize++;
                vertex_list.append(w);
                used[w] = true;
                edges.append({n,(int)w});
                st.append(w);
            }
        }
        std::sort(vertex_list.begin(), vertex_list.end());
        res.append(std::make_pair(std::make_pair(subtreesize, (int)(std::lower_bound(vertex_list.begin(), vertex_list.end(), subtreeroot)-vertex_list.begin())), list<list<INT>>(subtreesize+1)));
        for (pii& e : edges){
            int u = std::lower_bound(vertex_list.begin(), vertex_list.end(), e[0]) - vertex_list.begin();
            int v = std::lower_bound(vertex_list.begin(), vertex_list.end(), e[1]) - vertex_list.begin();
            res.back().second[u].append(v);
            res.back().second[v].append(u);
        }
    }
    return res;
}

template <typename INT>
std::pair<list<INT>, list<std::pair<INT, list<INT>>>> subtree_size(int N, const list<list<INT>>& E, int root) {
    list<bool> used(N, false);
    list<INT> res(N, 0);
    list<std::pair<INT, list<INT>>> res2(N, {static_cast<INT>(-1), list<INT>()});
    std::function<INT(INT)> dfs = [&](INT n){
        used[n] = true;
        for (auto& w : E[n]){
            if (used[w]){continue;}
            res2[w].first = n;
            res2[n].second.append(w);
            res[n] += dfs(w);
        }
        res[n] += 1;
        return res[n];
    };
    used[root] = true;
    res[root] = dfs(root);
    return std::make_pair(res, res2);
}


struct HLD{
private:
    const int N;
    const int M;
    const list<list<pii>>& E;
    const list<array<int,3>>& E2;

    list<pii> parent; //{親の番号, 親に行くときに使う辺番号}
    list<list<int>> heavy_block; //各heavy-block内の頂点リスト
    list<pii> heavy_block_id; //{どのidのblockか, そのblockでのindex}
    list<int> dfs_order; //行きがけ順 (0-indexed)
    list<int> dfs_order_inv; //行きがけ順の逆置換 (0-indexed)

    bool initialized;

public:
    HLD(const NoWeightTree& T): N(T.N), M(T.M), E(T.E), E2(T.E2), initialized(false){}
    HLD() = delete;

    void init(){
        if (M != N-1){
            log_error<true>("Tree must have exactly N-1 edges.");
        }
        
        parent.assign(N, {-1, -1});
        dfs_order.reserve(N);
        list<bool> used(N, false);
        list<bool> visiting(N, false);
        list<int> subtree_size(N, 0);
        list<bool> heavy(N-1, false);
        list<int> heavy_child_edge_id(N, -1);

        std::function<void(int,int)> dfs = [&](int now, int prev_edge_id){
            visiting[now] = true;
            dfs_order.append(now);
            int subtree_size_max = -1;
            int subtree_size_max_edge_id = -1;
            for (const auto& [w, id] : E[now]){
                if (used[w] && visiting[w] && id != prev_edge_id){
                    log_error<true>("Cycle detected.");
                }
                if (used[w]){continue;}
                used[w] = true;
                parent[w][0] = now;
                parent[w][1] = id;
                dfs(w, id);
                subtree_size[now] += subtree_size[w];
                if (subtree_size_max < subtree_size[w]){
                    subtree_size_max = subtree_size[w];
                    subtree_size_max_edge_id = id;
                }
            }
            if (subtree_size_max_edge_id != -1){
                heavy[subtree_size_max_edge_id] = true;
                heavy_child_edge_id[now] = subtree_size_max_edge_id;
            }
            visiting[now] = false;
            subtree_size[now]++;
        };
        used[0] = true;
        dfs(0,-1);

        used.assign(N,false);
        
        heavy_block = list<list<int>>();
        heavy_block_id.assign(N, {-1, -1});
        
        dfs_order.reverse();

        for (int v : dfs_order){
            if (used[v]){continue;}

            heavy_block.append({});
            heavy_block_id[v] = {(int)heavy_block.size()-1, -1};
            heavy_block.back().append(v);
            used[v] = true;

            while (parent[v][0] != -1 && !used[parent[v][0]] && heavy[parent[v][1]]){
                v = parent[v][0];
                heavy_block.back().append(v);
                heavy_block_id[v] = {(int)heavy_block.size()-1, -(int)heavy_block.back().size()};
                used[v] = true;
            }
            heavy_block.back().reverse();
        }
        for (int i = 0; i < N; i++){
            heavy_block_id[i][1] += heavy_block[heavy_block_id[i][0]].size();
        }

        deque2<int> dq;
        dq.append(0);
        dfs_order_inv.assign(static_cast<uint>(N), -1);
        int t = 0;
        while (!dq.empty()){
            int n = dq.pop();
            dfs_order[t] = n;
            dfs_order_inv[n] = t;
            t++;
            int hcei = heavy_child_edge_id[n];
            int hc = -1;
            for (const auto& [w, id] : E[n]){
                if (dfs_order_inv[w] != -1){continue;}
                if (id == hcei){hc = w;continue;}
                dq.append(w);
            }
            if (hc != -1){
                dq.append(hc);
            }
        }
        initialized = true;
    }
    
    /// @brief heavy-edgeで連結されたパス(heavy-blockとする)のそれぞれがどの頂点から構成されているかを返す。基本的に根(頂点0)から近い順に列挙されている。
    list<list<int>> get_heavy_block(){check_initialized(); return heavy_block;}

    /// @brief 各頂点が、どの番号のheavy-blockの、どのindexにあるかを返す。
    list<pii> get_heavy_block_id(){check_initialized(); return heavy_block_id;}

    /// @brief 各頂点の親と、そこに向かう辺の番号を返す。
    list<pii> get_parent(){check_initialized(); return parent;}

    /// @brief 指定した2頂点の間のLCA(最近共通祖先)を求める。
    int lca(int u, int v){
        check_initialized();
        while (heavy_block_id[u][0] != heavy_block_id[v][0]){
            if (dfs_order_inv[u] < dfs_order_inv[v]){
                v = parent[heavy_block[heavy_block_id[v][0]][0]][0];
            }
            else{
                u = parent[heavy_block[heavy_block_id[u][0]][0]][0];
            }
        }
        return heavy_block_id[u][1] < heavy_block_id[v][1] ? u : v;
    }

    /// @brief 指定した頂点`v`から根(頂点0)に向かって指定した量`k`だけ辺をたどったあとの頂点を返す。存在しなければ-1が返される。
    int level_ancestor_problem(int v, int k){
        check_initialized();
        while (true){
            if (v == -1){break;}
            if (heavy_block_id[v][1] >= k){
                v = heavy_block[heavy_block_id[v][0]][heavy_block_id[v][1]-k];
                break;
            }
            else{
                k -= heavy_block_id[v][1]+1;
                v = parent[heavy_block[heavy_block_id[v][0]][0]][0];
            }
        }
        return v;
    }

    ///@brief 指定した頂点`u`から指定した頂点`v`に向かう単純パスを、(両端点にu,vを含む)0-indexed配列にしたとき、そのk番目を求める。存在しなければ-1が返される。
    int jump_on_tree(int u, int v, int k){
        int u2 = u, v2 = v;
        check_initialized();
        int dist_u = 0, dist_v = 0;
        while (heavy_block_id[u][0] != heavy_block_id[v][0]){
            if (dfs_order_inv[u] < dfs_order_inv[v]){
                dist_v += heavy_block_id[v][1]+1;
                v = parent[heavy_block[heavy_block_id[v][0]][0]][0];
            }
            else{
                dist_u += heavy_block_id[u][1]+1;
                u = parent[heavy_block[heavy_block_id[u][0]][0]][0];
            }
        }
        if (heavy_block_id[u][1] < heavy_block_id[v][1]){
            dist_v += heavy_block_id[v][1]-heavy_block_id[u][1];
        }
        else{
            dist_u += heavy_block_id[u][1]-heavy_block_id[v][1];
        }
        if (k > dist_u+dist_v){return -1;}
        else if (k <= dist_u){
            return level_ancestor_problem(u2, k);
        }
        else{
            return level_ancestor_problem(v2, dist_v-k+dist_u);
        }
    }

    /// @brief 2点を指定し、その間を結ぶパスをheavy-block内の区間に分割して返す。分割されたパスは、{heavy-blockの番号, [開始点, 終了点)}のリストで返される。開始点->終了点は、uからvに向かう順であるとは限らず、分割されたブロックの順序も未定義である。
    list<array<int, 3>> enumerate_path(int u, int v){
        check_initialized();
        list<array<int, 3>> res;
        while (heavy_block_id[u][0] != heavy_block_id[v][0]){
            if (dfs_order_inv[u] < dfs_order_inv[v]){
                res.append({heavy_block_id[v][0], 0, heavy_block_id[v][1]+1});
                v = parent[heavy_block[heavy_block_id[v][0]][0]][0];
            }
            else{
                res.append({heavy_block_id[u][0], 0, heavy_block_id[u][1]+1});
                u = parent[heavy_block[heavy_block_id[u][0]][0]][0];
            }
        }
        res.append({heavy_block_id[u][0], std::min(heavy_block_id[u][1], heavy_block_id[v][1]), std::max(heavy_block_id[u][1], heavy_block_id[v][1])+1});
        return res;
    }

    /// @brief 2点を指定し、その間を結ぶパスをheavy-block内の区間に分割して返す。分割されたパスは、{heavy-blockの番号, [開始点, 終了点), 向き}のリストで返される。開始点->終了点がu->vの順なら第四成分は0、逆のときは第四成分は1になる。
    list<array<int, 4>> enumerate_path_ordered(int u, int v){
        check_initialized();
        list<array<int, 4>> res_u, res_v;
        while (heavy_block_id[u][0] != heavy_block_id[v][0]){
            if (dfs_order_inv[u] < dfs_order_inv[v]){
                res_v.append({heavy_block_id[v][0], 0, heavy_block_id[v][1]+1, 0});
                v = parent[heavy_block[heavy_block_id[v][0]][0]][0];
            }
            else{
                res_u.append({heavy_block_id[u][0], 0, heavy_block_id[u][1]+1, 1});
                u = parent[heavy_block[heavy_block_id[u][0]][0]][0];
            }
        }
        if (heavy_block_id[u][1] < heavy_block_id[v][1]){
            res_v.append({heavy_block_id[v][0], heavy_block_id[u][1], heavy_block_id[v][1]+1, 0});
        }
        else{
            res_u.append({heavy_block_id[u][0], heavy_block_id[v][1], heavy_block_id[u][1]+1, 1});
        }
        return res_u+res_v;
    }

    private:
    void check_initialized(){
        if (initialized){return;}
        log_error<true>("ValueError: HLD info is not initialized");
    }

};

}

#endif /* TREE__HPP_ */
