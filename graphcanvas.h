#pragma once
#include "graphengine.h"
#include <QWidget>
#include <QPointF>
#include <vector>
#include <map>

class GraphCanvas : public QWidget {
    Q_OBJECT
public:
    explicit GraphCanvas(QWidget* parent = nullptr);
    void setGraph(const GraphEngine* graph);
    void applyStep(const AnimStep& step);
    void resetColors();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    const GraphEngine* graph_ = nullptr;
    std::vector<QPointF> nodePos_;
    std::vector<int> nodeState_; // 0:Unvisited, 1:Active, 2:Finalized

    struct EdgeKey {
        int a, b;
        bool operator<(const EdgeKey& o) const { return a != o.a ? a < o.a : b < o.b; }
    };
    std::map<EdgeKey, int> edgeStates_;
    int activeNodeA_ = -1, activeNodeB_ = -1;
    void recalcPositions();
    static constexpr int NODE_RADIUS = 18;
};