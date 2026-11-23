#ifndef TREE__HPP_
#define TREE__HPP_

#include <algorithm>
#include <array>
#include <cassert>
#include <deque.hpp>
#include <functional>
#include <list.hpp>
#include <utility>
#include <graph.hpp>
using namespace std;
using pii = array<int,2>;


struct NoWeightTree : public NoWeightGraph{
    NoWeightTree(int vertex_num = 0): NoWeightGraph(vertex_num){};
    
    void add_directed_edge(int u, int v) = delete;
    void add_undirected_edge(int u, int v) = delete;

    void add_edge(int u, int v){
        if (M == N-1){
            cerr << "Tree must have exactly N-1 edges." << endl;
            assert(false);
        }
        E[u].append({v,M});
        E[v].append({u,M});
        E2[M] = {u,v,M};
        M++;
    }

    int diameter_length(){
        auto d = BFS_distance_array({0});
        int M = -1, Midx = -1;
        for (int i = 0; i < N; i++){
            if (d[i] > M){
                M = d[i];
                Midx = i;
            }
        }
        d = std::move(BFS_distance_array({Midx}));
        return *max_element(d.begin(), d.end());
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
        auto e = std::move(BFS_path_construction_info({Midx}));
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

    void lca_init(){}

    int lca(int u, int v){}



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
template<typename INT> list<pair<pair<int, int>, list<list<INT>>>> tree_decomposition(int N, const list<list<INT>>& E, int centroid){
    list<pair<pair<int, int>, list<list<INT>>>> res;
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
        sort(vertex_list.begin(), vertex_list.end());
        res.append(make_pair(make_pair(subtreesize, (int)(lower_bound(vertex_list.begin(), vertex_list.end(), subtreeroot)-vertex_list.begin())), list<list<INT>>(subtreesize+1)));
        for (pii& e : edges){
            int u = lower_bound(vertex_list.begin(), vertex_list.end(), e[0]) - vertex_list.begin();
            int v = lower_bound(vertex_list.begin(), vertex_list.end(), e[1]) - vertex_list.begin();
            res.back().second[u].append(v);
            res.back().second[v].append(u);
        }
    }
    return res;
}

template <typename INT>
pair<list<INT>, list<pair<INT, list<INT>>>> subtree_size(int N, const list<list<INT>>& E, int root) {
    list<bool> used(N, false);
    list<INT> res(N, 0);
    list<pair<INT, list<INT>>> res2(N, {static_cast<INT>(-1), list<INT>()});
    function<INT(INT)> dfs = [&](INT n){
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
    return make_pair(res, res2);
}


struct HLD{
    const int N;
    const int M;
    const list<list<pii>>& E;
    const list<array<int,3>> E2;

    list<pii> parent; //{親の番号, 親に行くときに使う辺番号}
    list<list<int>> heavy_block;
    list<pii> heavy_block_id; //{どのidのblockか, そのblockでのindex}


    HLD(const NoWeightTree& T): N(T.N), M(T.M), E(T.E), E2(T.E2){}
    HLD() = delete;

    void init(){
        if (M != N-1){
            cerr << "Tree must have exactly N-1 edges." << endl;
            assert(false);
        }
        
        parent.assign(N, {-1, -1});
        list<bool> used(N, false);
        list<bool> visiting(N, false);
        list<int> dfs_order; dfs_order.reserve(N);
        list<int> subtree_size(N, 0);
        list<bool> heavy(N-1, false);

        function<void(int,int)> dfs = [&](int now, int prev_edge_id){
            visiting[now] = true;
            dfs_order.append(now);
            int subtree_size_max = -1;
            int subtree_size_max_edge_id = -1;
            for (auto [w,id] : E[now]){
                if (used[w] && visiting[w] && id != prev_edge_id){
                    cerr << "Cycle detected." << endl;
                    assert(false);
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
            heavy[subtree_size_max_edge_id] = true;
            visiting[now] = false;
            subtree_size[now]++;
        };
        used[0] = true;
        dfs(0,-1);

        used.assign(N,false);
        
        heavy_block.clear();


        dfs_order.reverse();
        
        for (int v : dfs_order){
            if (used[v]){continue;}

            heavy_block.append({});
            heavy_block_id[v] = {(int)heavy_block.size()-1, (int)heavy_block[-1].size()};
            heavy_block[-1].append(v);
            used[v] = true;

            while (parent[v][0] != -1 && !used[parent[v][0]] && heavy[parent[v][1]]){
                v = parent[v][0];
                heavy_block_id[v] = {(int)heavy_block.size()-1, (int)heavy_block[-1].size()};
                heavy_block[-1].append(v);
                used[v] = true;
            }
            heavy_block[-1].reverse();
        }

    }


};



#endif /* TREE__HPP_ */