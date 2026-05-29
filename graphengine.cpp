#include "graphengine.h"
#include <algorithm>
#include <random>
#include <sstream>
#include <QRegularExpression>

GraphEngine::GraphEngine(int vertices, bool directed) : V(0), directed_(directed) {
    if (vertices > 0) reset(vertices, directed);
}

void GraphEngine::reset(int vertices, bool directed) {
    V        = vertices;
    directed_ = directed;
    adj.assign(V, {});
    edgeList.clear();
}

void GraphEngine::addEdge(int src, int dst, int weight) {
    if (src < 0 || dst < 0 || src >= V || dst >= V) return;
    adj[src].push_back({dst, weight});
    if (!directed_) adj[dst].push_back({src, weight});
    edgeList.push_back({src, dst, weight});
}

void GraphEngine::generateRandom(int vertices, bool dense) {
    reset(vertices, false);
    std::mt19937 rng(std::random_device{}());
    auto randWeight = [&](){ return std::uniform_int_distribution<int>(1, 20)(rng); };

    for (int i = 0; i < vertices - 1; ++i)
        addEdge(i, i + 1, randWeight());

    int targetEdges = dense ? std::max(vertices - 1, vertices * vertices / 4) : std::max(vertices - 1, vertices);
    int attempts = 0;
    while (numEdges() < targetEdges && attempts < targetEdges * 10) {
        ++attempts;
        int u = std::uniform_int_distribution<int>(0, vertices - 1)(rng);
        int v = std::uniform_int_distribution<int>(0, vertices - 1)(rng);
        if (u == v) continue;
        bool exists = false;
        for (auto& [nb, _] : adj[u]) if (nb == v) { exists = true; break; }
        if (!exists) addEdge(u, v, randWeight());
    }
}

QString GraphEngine::parseEdgeList(const QString& text, int vertices) {
    reset(vertices, false);
    QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith('#')) continue;
        QStringList parts = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 2) return QString("Bad line: \"%1\"").arg(trimmed);
        bool ok1, ok2, ok3;
        int src = parts[0].toInt(&ok1);
        int dst = parts[1].toInt(&ok2);
        int wt  = (parts.size() >= 3) ? parts[2].toInt(&ok3) : (ok3 = true, 1);
        if (!ok1 || !ok2 || !ok3) return QString("Non-integer values: \"%1\"").arg(trimmed);
        if (src < 0 || src >= vertices || dst < 0 || dst >= vertices) return QString("Out of range: \"%1\"").arg(trimmed);
        if (wt < 0) return QString("Negative weights not supported: \"%1\"").arg(trimmed);
        addEdge(src, dst, wt);
    }
    return {};
}

DSU::DSU(int n) : parent(n), rank_(n, 0), operations(0) {
    for (int i = 0; i < n; ++i) parent[i] = i;
}
int DSU::find(int x) {
    ++operations;
    if (parent[x] != x) parent[x] = find(parent[x]);
    return parent[x];
}
bool DSU::unite(int x, int y) {
    ++operations;
    int px = find(x), py = find(y);
    if (px == py) return false;
    if (rank_[px] < rank_[py]) std::swap(px, py);
    parent[py] = px;
    if (rank_[px] == rank_[py]) ++rank_[px];
    return true;
}