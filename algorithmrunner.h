#pragma once
#include "graphengine.h"
#include <QObject>
#include <vector>

class AlgorithmRunner : public QObject {
    Q_OBJECT
public:
    enum Algorithm { 
        BFS, 
        DIJKSTRA, 
        KRUSKAL,
        DFS,
        PRIM,
        BELLMAN_FORD,
        FLOYD_WARSHALL
    };
    
    explicit AlgorithmRunner(QObject* parent = nullptr);
    AlgoMetrics benchmark(const GraphEngine& graph, Algorithm algo, int startNode = 0);
    void prepareAnimation(const GraphEngine& graph, Algorithm algo, int startNode = 0);
    bool hasNextStep() const;
    AnimStep nextStep();
    const AlgoMetrics& metrics() const { return metrics_; }

signals:
    void stepReady(const AnimStep& step);

private:
    std::vector<AnimStep> steps_;
    int                   stepIndex_ = 0;
    AlgoMetrics           metrics_;
    
    void buildBFS      (const GraphEngine& g, int start);
    void buildDijkstra (const GraphEngine& g, int start);
    void buildKruskal  (const GraphEngine& g);
    void buildDFS      (const GraphEngine& g, int start);
    void buildPrims    (const GraphEngine& g);
    void buildBellmanFord(const GraphEngine& g, int start);
    void buildFloydWarshall(const GraphEngine& g);
};