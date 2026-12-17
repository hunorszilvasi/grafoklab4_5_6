#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

// a) Bináris fa és DFS bejárásai
struct TreeNode {
    string value;
    unique_ptr<TreeNode> left, right;
    explicit TreeNode(string v) : value(std::move(v)) {}
};

void preorder(const TreeNode* n, vector<string>& out) {
    if (!n) return;
    out.push_back(n->value);
    preorder(n->left.get(), out);
    preorder(n->right.get(), out);
}
void inorder(const TreeNode* n, vector<string>& out) {
    if (!n) return;
    inorder(n->left.get(), out);
    out.push_back(n->value);
    inorder(n->right.get(), out);
}
void postorder(const TreeNode* n, vector<string>& out) {
    if (!n) return;
    postorder(n->left.get(), out);
    postorder(n->right.get(), out);
    out.push_back(n->value);
}
void printList(const vector<string>& values) {
    for (size_t i = 0; i < values.size(); ++i)
        cout << (i ? " " : "") << values[i];
    cout << '\n';
}

struct Graph {
    vector<vector<int>> adj;
    bool directed;
    Graph(int n, bool isDirected) : adj(n), directed(isDirected) {}
    void addEdge(int u, int v) {
        adj.at(u).push_back(v);
        if (!directed) adj.at(v).push_back(u);
    }
};

// b) Irányított kör: fehér/szürke/fekete, a szürke csúcs visszaél.
bool hasDirectedCycle(const Graph& g) {
    vector<int> state(g.adj.size(), 0);
    function<bool(int)> dfs = [&](int u) {
        state[u] = 1;
        for (int v : g.adj[u]) {
            if (state[v] == 1) return true;
            if (state[v] == 0 && dfs(v)) return true;
        }
        state[u] = 2;
        return false;
    };
    for (int u = 0; u < static_cast<int>(g.adj.size()); ++u)
        if (state[u] == 0 && dfs(u)) return true;
    return false;
}

// b) Irányítatlan kör: a szülőcsúcsba visszavezető él nem kör.
bool hasUndirectedCycle(const Graph& g) {
    vector<bool> seen(g.adj.size(), false);
    function<bool(int, int)> dfs = [&](int u, int parent) {
        seen[u] = true;
        for (int v : g.adj[u]) {
            if (!seen[v]) {
                if (dfs(v, u)) return true;
            } else if (v != parent) return true;
        }
        return false;
    };
    for (int u = 0; u < static_cast<int>(g.adj.size()); ++u)
        if (!seen[u] && dfs(u, -1)) return true;
    return false;
}

// c) DFS-es topologikus rendezés, ciklus esetén hiba.
vector<int> topologicalSort(const Graph& g) {
    if (!g.directed) throw invalid_argument("A topologikus rendezés irányított gráfot kér.");
    vector<int> state(g.adj.size(), 0), order;
    function<void(int)> dfs = [&](int u) {
        state[u] = 1;
        for (int v : g.adj[u]) {
            if (state[v] == 1) throw invalid_argument("A gráf körös, nem DAG.");
            if (state[v] == 0) dfs(v);
        }
        state[u] = 2;
        order.push_back(u);
    };
    for (int u = 0; u < static_cast<int>(g.adj.size()); ++u)
        if (state[u] == 0) dfs(u);
    reverse(order.begin(), order.end());
    return order;
}

// d) Az összes egyszerű út (egy útban csúcs nem ismétlődhet).
vector<vector<int>> allPaths(const Graph& g, int start, int target) {
    vector<vector<int>> result;
    vector<int> path{start};
    vector<bool> used(g.adj.size(), false);
    used.at(start) = true;
    function<void(int)> dfs = [&](int u) {
        if (u == target) { result.push_back(path); return; }
        for (int v : g.adj[u]) if (!used[v]) {
            used[v] = true;
            path.push_back(v);
            dfs(v);
            path.pop_back();
            used[v] = false;
        }
    };
    dfs(start);
    return result;
}

// e) Négyirányú DFS Flood Fill; visszaadja a kiszínezett cellák koordinátáit.
vector<pair<int, int>> floodFill(vector<string>& grid, int row, int col, char color) {
    vector<pair<int, int>> changed;
    if (grid.empty() || row < 0 || row >= static_cast<int>(grid.size()) ||
        col < 0 || col >= static_cast<int>(grid[0].size())) return changed;
    const char old = grid[row][col];
    if (old == color) return changed;
    function<void(int, int)> dfs = [&](int r, int c) {
        if (r < 0 || r >= static_cast<int>(grid.size()) ||
            c < 0 || c >= static_cast<int>(grid[0].size()) || grid[r][c] != old) return;
        grid[r][c] = color;
        changed.emplace_back(r, c);
        dfs(r - 1, c); dfs(r + 1, c); dfs(r, c - 1); dfs(r, c + 1);
    };
    dfs(row, col);
    return changed;
}

// f) Szomszédsági lista (a README Mermaid-ábrát is tartalmaz).
void printGraph(const Graph& g) {
    for (size_t u = 0; u < g.adj.size(); ++u) {
        cout << u << ": ";
        if (g.adj[u].empty()) cout << "-";
        for (size_t i = 0; i < g.adj[u].size(); ++i)
            cout << (i ? ", " : "") << g.adj[u][i];
        cout << '\n';
    }
}
void printGrid(const vector<string>& grid) {
    const string reset = "\033[0m";
    for (const auto& row : grid) {
        for (char cell : row) {
            string color = cell == 'G' ? "\033[92m" : cell == 'R' ? "\033[91m" : "\033[90m";
            cout << color << cell << reset << ' ';
        }
        cout << '\n';
    }
}

int main() {
    auto root = make_unique<TreeNode>("A");
    root->left = make_unique<TreeNode>("B");
    root->right = make_unique<TreeNode>("C");
    root->left->left = make_unique<TreeNode>("D");
    root->left->right = make_unique<TreeNode>("E");
    root->right->right = make_unique<TreeNode>("F");
    vector<string> values;
    preorder(root.get(), values); cout << "Preorder: "; printList(values); values.clear();
    inorder(root.get(), values); cout << "Inorder: "; printList(values); values.clear();
    postorder(root.get(), values); cout << "Postorder: "; printList(values);

    Graph undirected(4, false);
    for (auto [u, v] : vector<pair<int,int>>{{0,1},{1,2},{2,0},{2,3}}) undirected.addEdge(u,v);
    cout << "Irányítatlan kör van: " << (hasUndirectedCycle(undirected) ? "igen" : "nem") << '\n';

    Graph dag(4, true);
    for (auto [u, v] : vector<pair<int,int>>{{0,1},{0,2},{1,3},{2,3}}) dag.addEdge(u,v);
    Graph cyclic(3, true);
    cyclic.addEdge(0,1); cyclic.addEdge(1,2); cyclic.addEdge(2,0);
    cout << "Irányított kör van: " << (hasDirectedCycle(cyclic) ? "igen" : "nem") << '\n';
    cout << "DAG topologikus sorrendje: ";
    for (int v : topologicalSort(dag)) cout << v << ' ';
    cout << "\nDAG szomszédsági listája:\n"; printGraph(dag);
    cout << "0-ból 3-ba vezető utak:\n";
    for (const auto& path : allPaths(dag, 0, 3)) {
        for (size_t i = 0; i < path.size(); ++i) cout << (i ? " -> " : "") << path[i];
        cout << '\n';
    }

    vector<string> grid = {"..R..", "..RR.", ".R...", "....."};
    cout << "Flood Fill előtt:\n"; printGrid(grid);
    auto changed = floodFill(grid, 0, 0, 'G');
    cout << "Flood Fill után (" << changed.size() << " cella):\n"; printGrid(grid);

    cout << "\nMérés: irányított lánc körvizsgálata, 5 futás átlaga\n";
    cout << "Csúcsok | Élek | Átlagidő (ms)\n";
    for (int n : {100, 1000, 10000}) {
        Graph line(n, true);
        for (int i = 0; i + 1 < n; ++i) line.addEdge(i, i + 1);
        constexpr int repeats = 5;
        auto begin = chrono::steady_clock::now();
        for (int i = 0; i < repeats; ++i) (void)hasDirectedCycle(line);
        auto end = chrono::steady_clock::now();
        double ms = chrono::duration<double, milli>(end - begin).count() / repeats;
        cout << setw(7) << n << " | " << setw(5) << n - 1 << " | "
             << fixed << setprecision(4) << ms << '\n';
    }
}
