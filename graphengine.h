#pragma once
#include <vector>
#include <string>
#include <functional>
#include <QString>

struct Edge {
    int src, dst, weight;
};

enum class StepType {
    NodeVisit,
    EdgeActive,
    EdgeFinalized,
    NodeFinalized,
    Done
};

struct AnimStep {
    StepType type  = StepType::Done;
    int      nodeA = -1;
    int      nodeB = -1;
    int      weight = 0;
    QString  logMsg;
};

struct AlgoMetrics {
    long long executionTimeMicros = 0;
    long long nodeVisits          = 0;
    long long edgeRelaxations     = 0;
    long long comparisons         = 0;
    QString   complexityLabel;
    QString   algorithmName;
};

class GraphEngine {
public:
    explicit GraphEngine(int vertices = 0, bool directed = false);
    void reset(int vertices, bool directed = false);
    void addEdge(int src, int dst, int weight);
    int  numVertices() const { return V; }
    int  numEdges()    const { return static_cast<int>(edgeList.size()); }
    bool isDirected()  const { return directed_; }
    const std::vector<std::pair<int,int>>& neighbors(int u) const { return adj[u]; }
    const std::vector<Edge>& edges() const { return edgeList; }
    void generateRandom(int vertices, bool dense);
    QString parseEdgeList(const QString& text, int vertices);

private:
    int V;
    bool directed_;
    std::vector<std::vector<std::pair<int,int>>> adj;
    std::vector<Edge> edgeList;
};

class DSU {
public:
    explicit DSU(int n);
    int  find(int x);
    bool unite(int x, int y);
    long long operations = 0;
private:
    std::vector<int> parent, rank_;
};
