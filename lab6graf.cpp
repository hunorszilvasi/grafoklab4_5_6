#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace std;

struct Edge {
    int u, v;
    long long weight;
};

struct MSTResult {
    vector<Edge> edges;
    long long totalWeight = 0;
};

// Prim: minden lépésben a legkisebb, fán kívülre vezető élt választjuk.
MSTResult prim(int n, const vector<Edge>& edges) {
    if (n == 0) return {};
    vector<vector<pair<int, long long>>> adj(n);
    for (const auto& e : edges) {
        adj.at(e.u).push_back({e.v, e.weight});
        adj.at(e.v).push_back({e.u, e.weight});
    }

    using Item = tuple<long long, int, int>; // súly, célcsúcs, szülőcsúcs
    priority_queue<Item, vector<Item>, greater<Item>> pq;
    vector<bool> inTree(n, false);
    MSTResult result;
    pq.push({0, 0, -1});

    while (!pq.empty() && static_cast<int>(result.edges.size()) < n) {
        auto [weight, u, parent] = pq.top();
        pq.pop();
        if (inTree[u]) continue;
        inTree[u] = true;
        if (parent != -1) {
            result.edges.push_back({parent, u, weight});
            result.totalWeight += weight;
        }
        for (auto [v, w] : adj[u])
            if (!inTree[v]) pq.push({w, v, u});
    }
    if (static_cast<int>(result.edges.size()) != n - 1)
        throw runtime_error("A gráf nem összefüggő; csak minimális feszítőerdő létezik.");
    return result;
}

class DSU {
    vector<int> parent, rank;
public:
    explicit DSU(int n) : parent(n), rank(n, 0) {
        for (int i = 0; i < n; ++i) parent[i] = i;
    }
    int find(int x) { return parent[x] == x ? x : parent[x] = find(parent[x]); }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (rank[a] < rank[b]) swap(a, b);
        parent[b] = a;
        if (rank[a] == rank[b]) ++rank[a];
        return true;
    }
};

// Kruskal: súly szerint rendez, és csak körmentes éleket fogad el.
MSTResult kruskal(int n, vector<Edge> edges) {
    sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
        return a.weight < b.weight;
    });
    DSU dsu(n);
    MSTResult result;
    for (const auto& e : edges) {
        if (dsu.unite(e.u, e.v)) {
            result.edges.push_back(e);
            result.totalWeight += e.weight;
            if (static_cast<int>(result.edges.size()) == n - 1) break;
        }
    }
    if (n > 0 && static_cast<int>(result.edges.size()) != n - 1)
        throw runtime_error("A gráf nem összefüggő; csak minimális feszítőerdő létezik.");
    return result;
}

void printResult(const string& name, const MSTResult& result) {
    cout << name << " élei (u-v, súly):\n";
    for (const auto& e : result.edges)
        cout << "  " << e.u << "-" << e.v << ", " << e.weight << '\n';
    cout << "Összsúly: " << result.totalWeight << "\n\n";
}

// Determinisztikus, összefüggő ritka gráf a futásidő összehasonlításához.
vector<Edge> makeGraph(int n) {
    mt19937 rng(2026 + n);
    uniform_int_distribution<int> weight(1, 1000);
    vector<Edge> edges;
    for (int i = 1; i < n; ++i) edges.push_back({i - 1, i, weight(rng)});
    const int extra = 4 * n;
    uniform_int_distribution<int> vertex(0, n - 1);
    for (int i = 0; i < extra; ++i) {
        int u = vertex(rng), v = vertex(rng);
        if (u != v) edges.push_back({u, v, weight(rng)});
    }
    return edges;
}

int main() {
    // Mindkét algoritmus ugyanazt a bemenetet kapja.
    const vector<Edge> example = {
        {0, 1, 4}, {0, 2, 3}, {1, 2, 1}, {1, 3, 2},
        {2, 3, 4}, {3, 4, 2}, {4, 5, 6}, {3, 5, 3}, {2, 5, 7}
    };
    auto p = prim(6, example);
    auto k = kruskal(6, example);
    printResult("Prim", p);
    printResult("Kruskal", k);
    cout << "Az összsúly megegyezik: " << (p.totalWeight == k.totalWeight ? "igen" : "nem") << "\n\n";

    cout << "Futásidő-összehasonlítás (ritka, összefüggő gráf; 5 futás átlaga)\n";
    cout << "V | E | Prim (ms) | Kruskal (ms)\n";
    for (int n : {100, 500, 1000, 2000}) {
        const auto graph = makeGraph(n);
        constexpr int repeats = 5;
        volatile long long checksum = 0;
        auto startPrim = chrono::steady_clock::now();
        for (int i = 0; i < repeats; ++i) checksum += prim(n, graph).totalWeight;
        auto endPrim = chrono::steady_clock::now();
        auto startKruskal = chrono::steady_clock::now();
        for (int i = 0; i < repeats; ++i) checksum += kruskal(n, graph).totalWeight;
        auto endKruskal = chrono::steady_clock::now();
        const double pMs = chrono::duration<double, milli>(endPrim - startPrim).count() / repeats;
        const double kMs = chrono::duration<double, milli>(endKruskal - startKruskal).count() / repeats;
        cout << n << " | " << graph.size() << " | " << fixed << setprecision(4)
             << pMs << " | " << kMs << '\n';
    }
}
