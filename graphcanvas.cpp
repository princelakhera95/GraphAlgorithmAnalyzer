#include "graphcanvas.h"
#include <QPainter>
#include <cmath>

GraphCanvas::GraphCanvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(400, 400);
}

void GraphCanvas::setGraph(const GraphEngine* graph) {
    graph_ = graph; resetColors(); recalcPositions(); update();
}

void GraphCanvas::resetColors() {
    if (!graph_) return;
    nodeState_.assign(graph_->numVertices(), 0);
    edgeStates_.clear(); activeNodeA_ = -1; activeNodeB_ = -1; update();
}

void GraphCanvas::applyStep(const AnimStep& step) {
    if (!graph_) return;
    if (step.type == StepType::NodeVisit && step.nodeA >= 0) { nodeState_[step.nodeA] = 1; activeNodeA_ = step.nodeA; }
    else if (step.type == StepType::NodeFinalized && step.nodeA >= 0) { nodeState_[step.nodeA] = 2; activeNodeA_ = step.nodeA; }
    else if (step.type == StepType::EdgeActive) {
        activeNodeA_ = step.nodeA; activeNodeB_ = step.nodeB;
        EdgeKey k{std::min(step.nodeA, step.nodeB), std::max(step.nodeA, step.nodeB)};
        if (edgeStates_[k] != 2) edgeStates_[k] = 1;
    } else if (step.type == StepType::EdgeFinalized) {
        EdgeKey k{std::min(step.nodeA, step.nodeB), std::max(step.nodeA, step.nodeB)};
        edgeStates_[k] = 2; nodeState_[step.nodeA] = 2; nodeState_[step.nodeB] = 2;
        activeNodeA_ = step.nodeA; activeNodeB_ = step.nodeB;
    } else if (step.type == StepType::Done) { activeNodeA_ = -1; activeNodeB_ = -1; }
    update();
}

void GraphCanvas::recalcPositions() {
    if (!graph_) return;
    int V = graph_->numVertices(); nodePos_.resize(V);
    double cx = width() / 2.0, cy = height() / 2.0, r = std::min(cx, cy) * 0.75;
    for (int i = 0; i < V; ++i) {
        double theta = (2.0 * M_PI * i) / V - M_PI / 2.0;
        nodePos_[i] = QPointF(cx + r * std::cos(theta), cy + r * std::sin(theta));
    }
}

void GraphCanvas::resizeEvent(QResizeEvent* event) { QWidget::resizeEvent(event); recalcPositions(); }

void GraphCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing); p.fillRect(rect(), QColor("#0d1117"));
    if (!graph_ || graph_->numVertices() == 0) return;

    for (const auto& e : graph_->edges()) {
        EdgeKey k{std::min(e.src, e.dst), std::max(e.src, e.dst)};
        int state = edgeStates_[k];
        QColor ec = (state == 2) ? QColor("#48bb78") : (state == 1 ? QColor("#ed8936") : QColor("#4a5568"));
        p.setPen(QPen(ec, (state > 0 ? 2.5f : 1.2f)));
        p.drawLine(nodePos_[e.src], nodePos_[e.dst]);
        
        QPointF mid = (nodePos_[e.src] + nodePos_[e.dst]) / 2.0;
        p.setPen(QColor("#a0aec0"));
        p.drawText(mid, QString::number(e.weight));
    }

    for (int i = 0; i < graph_->numVertices(); ++i) {
        QColor nc = (nodeState_[i] == 2) ? QColor("#38a169") : (nodeState_[i] == 1 ? QColor("#e53e3e") : QColor("#2d3748"));
        p.setPen(QPen(nc.lighter(), 1.5)); p.setBrush(nc);
        p.drawEllipse(nodePos_[i], NODE_RADIUS, NODE_RADIUS);
        p.setPen(Qt::white); p.drawText(QRectF(nodePos_[i].x()-NODE_RADIUS, nodePos_[i].y()-NODE_RADIUS, NODE_RADIUS*2, NODE_RADIUS*2), Qt::AlignCenter, QString::number(i));
    }
}