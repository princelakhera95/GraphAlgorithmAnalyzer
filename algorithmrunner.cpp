#include "algorithmrunner.h"
#include <queue>
#include <climits>
#include <algorithm>
#include <chrono>

AlgorithmRunner::AlgorithmRunner(QObject* parent) : QObject(parent) {}

static QString complexityFor(AlgorithmRunner::Algorithm algo) {
    if (algo == AlgorithmRunner::BFS) return "O(V + E)";
    if (algo == AlgorithmRunner::DIJKSTRA) return "O(E log V)";
    if (algo == AlgorithmRunner::KRUSKAL) return "O(E log E)";
    if (algo == AlgorithmRunner::DFS) return "O(V + E)";
    if (algo == AlgorithmRunner::PRIM) return "O(E log V)";
    if (algo == AlgorithmRunner::BELLMAN_FORD) return "O(V * E)";
    return "O(V³)";
}

static QString nameFor(AlgorithmRunner::Algorithm algo) {
    if (algo == AlgorithmRunner::BFS) return "Breadth-First Search";
    if (algo == AlgorithmRunner::DIJKSTRA) return "Dijkstra's Shortest Path";
    if (algo == AlgorithmRunner::KRUSKAL) return "Kruskal's MST";
    if (algo == AlgorithmRunner::DFS) return "Depth-First Search";
    if (algo == AlgorithmRunner::PRIM) return "Prim's MST";
    if (algo == AlgorithmRunner::BELLMAN_FORD) return "Bellman-Ford Shortest Path";
    return "Floyd-Warshall All-Pairs";
}

AlgoMetrics AlgorithmRunner::benchmark(const GraphEngine& graph, Algorithm algo, int startNode) {
    AlgoMetrics m;
    m.algorithmName = nameFor(algo);
    m.complexityLabel = complexityFor(algo);
    auto t0 = std::chrono::high_resolution_clock::now();
    int V = graph.numVertices();

    if (algo == BFS) {
        std::vector<bool> visited(V, false);
        std::queue<int> q;
        visited[startNode] = true; m.nodeVisits++; q.push(startNode);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (auto& [v, w] : graph.neighbors(u)) {
                m.edgeRelaxations++; m.comparisons++;
                if (!visited[v]) { visited[v] = true; m.nodeVisits++; q.push(v); }
            }
        }
    } else if (algo == DIJKSTRA) {
        std::vector<int> dist(V, INT_MAX);
        std::priority_queue<std::pair<int,int>, std::vector<std::pair<int,int>>, std::greater<>> pq;
        dist[startNode] = 0; pq.push({0, startNode});
        while (!pq.empty()) {
            auto [d, u] = pq.top(); pq.pop(); m.comparisons++;
            if (d > dist[u]) continue;
            m.nodeVisits++;
            for (auto& [v, w] : graph.neighbors(u)) {
                m.edgeRelaxations++; m.comparisons++;
                if (dist[u] + w < dist[v]) { dist[v] = dist[u] + w; pq.push({dist[v], v}); }
            }
        }
    } else if (algo == KRUSKAL) {
        std::vector<Edge> sorted = graph.edges();
        std::sort(sorted.begin(), sorted.end(), [](const Edge& a, const Edge& b){ return a.weight < b.weight; });
        DSU dsu(V);
        for (auto& e : sorted) { m.edgeRelaxations++; m.comparisons++; dsu.unite(e.src, e.dst); }
        m.nodeVisits = dsu.operations;
    } else if (algo == DFS) {
        std::vector<bool> visited(V, false);
        std::vector<int> s;
        s.push_back(startNode);
        while (!s.empty()) {
            int u = s.back(); s.pop_back();
            m.comparisons++;
            if (!visited[u]) {
                visited[u] = true; m.nodeVisits++;
                for (auto& [v, w] : graph.neighbors(u)) {
                    m.comparisons++;
                    if (!visited[v]) { m.edgeRelaxations++; s.push_back(v); }
                }
            }
        }
    } else if (algo == PRIM) {
        std::vector<int> key(V, INT_MAX);
        std::vector<bool> inMST(V, false);
        std::priority_queue<std::pair<int,int>, std::vector<std::pair<int,int>>, std::greater<>> pq;
        key[0] = 0; pq.push({0, 0});
        while (!pq.empty()) {
            int u = pq.top().second; pq.pop(); m.comparisons++;
            if (inMST[u]) continue;
            inMST[u] = true; m.nodeVisits++;
            for (auto& [v, w] : graph.neighbors(u)) {
                m.comparisons++;
                if (!inMST[v] && w < key[v]) { key[v] = w; m.edgeRelaxations++; pq.push({key[v], v}); }
            }
        }
    } else if (algo == BELLMAN_FORD) {
        std::vector<int> dist(V, INT_MAX);
        dist[startNode] = 0;
        for (int i = 1; i <= V - 1; ++i) {
            bool changed = false;
            for (int u = 0; u < V; ++u) {
                if (dist[u] == INT_MAX) continue;
                for (auto& [v, w] : graph.neighbors(u)) {
                    m.comparisons++;
                    if (dist[u] + w < dist[v]) { dist[v] = dist[u] + w; m.edgeRelaxations++; m.nodeVisits++; changed = true; }
                }
            }
            if (!changed) break;
        }
    } else if (algo == FLOYD_WARSHALL) {
        const int INF = 1e7;
        std::vector<std::vector<int>> dist(V, std::vector<int>(V, INF));
        for (int i = 0; i < V; i++) {
            dist[i][i] = 0;
            for (auto& [v, w] : graph.neighbors(i)) dist[i][v] = w;
        }
        for (int k = 0; k < V; k++) {
            m.nodeVisits++;
            for (int i = 0; i < V; i++) {
                for (int j = 0; j < V; j++) {
                    m.comparisons++;
                    if (dist[i][k] < INF && dist[k][j] < INF) {
                        if (dist[i][k] + dist[k][j] < dist[i][j]) { dist[i][j] = dist[i][k] + dist[k][j]; m.edgeRelaxations++; }
                    }
                }
            }
        }
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    m.executionTimeMicros = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
    return m;
}

void AlgorithmRunner::prepareAnimation(const GraphEngine& graph, Algorithm algo, int startNode) {
    steps_.clear(); stepIndex_ = 0; metrics_ = AlgoMetrics{};
    metrics_.algorithmName = nameFor(algo); metrics_.complexityLabel = complexityFor(algo);
    auto t0 = std::chrono::high_resolution_clock::now();
    
    if (algo == BFS) buildBFS(graph, startNode);
    else if (algo == DIJKSTRA) buildDijkstra(graph, startNode);
    else if (algo == KRUSKAL) buildKruskal(graph);
    else if (algo == DFS) buildDFS(graph, startNode);
    else if (algo == PRIM) buildPrims(graph);
    else if (algo == BELLMAN_FORD) buildBellmanFord(graph, startNode);
    else if (algo == FLOYD_WARSHALL) buildFloydWarshall(graph);
    
    auto t1 = std::chrono::high_resolution_clock::now();
    metrics_.executionTimeMicros = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

    AnimStep done; done.type = StepType::Done;
    done.logMsg = QString("✓ Finished. Time: %1 µs").arg(metrics_.executionTimeMicros);
    steps_.push_back(done);
}

bool AlgorithmRunner::hasNextStep() const { return stepIndex_ < (int)steps_.size(); }
AnimStep AlgorithmRunner::nextStep() { return hasNextStep() ? steps_[stepIndex_++] : AnimStep{StepType::Done}; }

void AlgorithmRunner::buildBFS(const GraphEngine& g, int start) {
    int V = g.numVertices(); std::vector<bool> visited(V, false); std::queue<int> q;
    visited[start] = true; metrics_.nodeVisits++; q.push(start);
    steps_.push_back({StepType::NodeVisit, start, -1, 0, QString("BFS Root Node: %1").arg(start)});
    while (!q.empty()) {
        int u = q.front(); q.pop();
        steps_.push_back({StepType::NodeFinalized, u, -1, 0, QString("Pop node %1").arg(u)});
        for (auto& [v, w] : g.neighbors(u)) {
            metrics_.edgeRelaxations++; metrics_.comparisons++;
            steps_.push_back({StepType::EdgeActive, u, v, w, QString("Scan edge %1-%2").arg(u).arg(v)});
            if (!visited[v]) {
                visited[v] = true; metrics_.nodeVisits++; q.push(v);
                steps_.push_back({StepType::EdgeFinalized, u, v, w, QString("Discover node %1").arg(v)});
            }
        }
    }
}

void AlgorithmRunner::buildDijkstra(const GraphEngine& g, int start) {
    int V = g.numVertices(); std::vector<int> dist(V, INT_MAX); std::vector<bool> settled(V, false);
    std::priority_queue<std::pair<int,int>, std::vector<std::pair<int,int>>, std::greater<>> pq;
    dist[start] = 0; pq.push({0, start});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop(); metrics_.comparisons++;
        if (d > dist[u] || settled[u]) continue;
        settled[u] = true; metrics_.nodeVisits++;
        steps_.push_back({StepType::NodeFinalized, u, -1, 0, QString("Lock Shortest Path for %1").arg(u)});
        for (auto& [v, w] : g.neighbors(u)) {
            metrics_.edgeRelaxations++; metrics_.comparisons++;
            steps_.push_back({StepType::EdgeActive, u, v, w, QString("Evaluate path update for %1").arg(v)});
            if (dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w; pq.push({dist[v], v});
                steps_.push_back({StepType::EdgeFinalized, u, v, w, QString("Relaxed! New weight: %1").arg(dist[v])});
            }
        }
    }
}

void AlgorithmRunner::buildKruskal(const GraphEngine& g) {
    int V = g.numVertices(); std::vector<Edge> sorted = g.edges();
    std::sort(sorted.begin(), sorted.end(), [](const Edge& a, const Edge& b){ return a.weight < b.weight; });
    DSU dsu(V); int mstEdges = 0;
    for (auto& e : sorted) {
        metrics_.edgeRelaxations++; metrics_.comparisons++;
        steps_.push_back({StepType::EdgeActive, e.src, e.dst, e.weight, QString("Try edge %1-%2").arg(e.src).arg(e.dst)});
        if (dsu.unite(e.src, e.dst)) {
            mstEdges++; metrics_.nodeVisits += dsu.operations; dsu.operations = 0;
            steps_.push_back({StepType::EdgeFinalized, e.src, e.dst, e.weight, QString("Accept edge into Tree")});
            if (mstEdges == V - 1) break;
        } else {
            metrics_.nodeVisits += dsu.operations; dsu.operations = 0;
        }
    }
}

void AlgorithmRunner::buildDFS(const GraphEngine& g, int start) {
    int V = g.numVertices(); std::vector<bool> visited(V, false); std::vector<int> s;
    s.push_back(start);
    steps_.push_back({StepType::NodeVisit, start, -1, 0, QString("DFS Root Node: %1").arg(start)});
    while (!s.empty()) {
        int u = s.back(); s.pop_back();
        metrics_.comparisons++;
        if (!visited[u]) {
            visited[u] = true; metrics_.nodeVisits++;
            steps_.push_back({StepType::NodeFinalized, u, -1, 0, QString("DFS: Visited Node %1").arg(u)});
            for (auto& [v, w] : g.neighbors(u)) {
                metrics_.comparisons++;
                if (!visited[v]) {
                    metrics_.edgeRelaxations++;
                    steps_.push_back({StepType::EdgeActive, u, v, w, QString("DFS Discovered Edge: %1-%2").arg(u).arg(v)});
                    s.push_back(v);
                }
            }
        }
    }
}

void AlgorithmRunner::buildPrims(const GraphEngine& g) {
    int V = g.numVertices(); std::vector<int> key(V, INT_MAX); std::vector<bool> inMST(V, false); std::vector<int> parent(V, -1);
    std::priority_queue<std::pair<int,int>, std::vector<std::pair<int,int>>, std::greater<>> pq;
    if (V > 0) { key[0] = 0; pq.push({0, 0}); }
    while (!pq.empty()) {
        int u = pq.top().second; pq.pop(); metrics_.comparisons++;
        if (inMST[u]) continue;
        inMST[u] = true; metrics_.nodeVisits++;
        if (parent[u] != -1) {
            steps_.push_back({StepType::EdgeFinalized, parent[u], u, key[u], QString("Prim's: Added edge %1-%2 into tree").arg(parent[u]).arg(u)});
        }
        steps_.push_back({StepType::NodeFinalized, u, -1, 0, QString("Prim's Locked Node: %1").arg(u)});
        for (auto& [v, w] : g.neighbors(u)) {
            metrics_.comparisons++;
            if (!inMST[v]) {
                steps_.push_back({StepType::EdgeActive, u, v, w, QString("Prim's Evaluating Neighbor: %1").arg(v)});
                if (w < key[v]) {
                    key[v] = w; parent[v] = u; metrics_.edgeRelaxations++; pq.push({key[v], v});
                }
            }
        }
    }
}

void AlgorithmRunner::buildBellmanFord(const GraphEngine& g, int start) {
    int V = g.numVertices(); std::vector<int> dist(V, INT_MAX); dist[start] = 0;
    steps_.push_back({StepType::NodeVisit, start, -1, 0, QString("Bellman-Ford Source: %1").arg(start)});
    for (int i = 1; i <= V - 1; ++i) {
        bool changed = false;
        steps_.push_back({StepType::NodeVisit, -1, -1, 0, QString("--- Relaxation Pass %1 ---").arg(i)});
        for (int u = 0; u < V; ++u) {
            if (dist[u] == INT_MAX) continue;
            for (auto& [v, w] : g.neighbors(u)) {
                metrics_.comparisons++;
                steps_.push_back({StepType::EdgeActive, u, v, w, QString("Bellman-Ford Checking: %1-%2").arg(u).arg(v)});
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w; metrics_.edgeRelaxations++; metrics_.nodeVisits++; changed = true;
                    steps_.push_back({StepType::EdgeFinalized, u, v, w, QString("Bellman-Ford Relaxed! Dist[%1] = %2").arg(v).arg(dist[v])});
                }
            }
        }
        if (!changed) break;
    }
}

void AlgorithmRunner::buildFloydWarshall(const GraphEngine& g) {
    int V = g.numVertices(); const int INF = 1e7;
    std::vector<std::vector<int>> dist(V, std::vector<int>(V, INF));
    for (int i = 0; i < V; i++) {
        dist[i][i] = 0;
        for (auto& [v, w] : g.neighbors(i)) dist[i][v] = w;
    }
    for (int k = 0; k < V; k++) {
        metrics_.nodeVisits++;
        steps_.push_back({StepType::NodeVisit, k, -1, 0, QString("Floyd-Warshall: Row/Col dynamic evaluation around pivot %1").arg(k)});
        for (int i = 0; i < V; i++) {
            for (int j = 0; j < V; j++) {
                metrics_.comparisons++;
                if (dist[i][k] < INF && dist[k][j] < INF) {
                    if (dist[i][k] + dist[k][j] < dist[i][j]) {
                        dist[i][j] = dist[i][k] + dist[k][j]; metrics_.edgeRelaxations++;
                        steps_.push_back({StepType::EdgeActive, i, j, dist[i][j], QString("Floyd-Warshall updated shortcut path matrix (%1->%2)").arg(i).arg(j)});
                    }
                }
            }
        }
    }
}