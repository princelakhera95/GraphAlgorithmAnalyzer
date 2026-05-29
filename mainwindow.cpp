#include "mainwindow.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QApplication>
#include <QFormLayout>

// Helper: map combo index -> AlgorithmRunner::Algorithm
static AlgorithmRunner::Algorithm indexToAlgo(int idx) {
    switch (idx) {
        case 0: return AlgorithmRunner::BFS;
        case 1: return AlgorithmRunner::DFS;
        case 2: return AlgorithmRunner::DIJKSTRA;
        case 3: return AlgorithmRunner::BELLMAN_FORD;
        case 4: return AlgorithmRunner::KRUSKAL;
        case 5: return AlgorithmRunner::PRIM;
        case 6: return AlgorithmRunner::FLOYD_WARSHALL;
        default: return AlgorithmRunner::BFS;
    }
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Graph Algorithm Visualizer"); resize(1280, 740);
    QWidget* central = new QWidget(this); setCentralWidget(central);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);

    // ── Left Control Panel ──────────────────────────────────────────────────
    QWidget* leftPanel = new QWidget; QVBoxLayout* lLayout = new QVBoxLayout(leftPanel);

    QGroupBox* randBox = new QGroupBox("Random Graph Settings");
    QFormLayout* rForm = new QFormLayout(randBox);
    randVertSpin_ = new QSpinBox; randVertSpin_->setRange(3, 50); randVertSpin_->setValue(10);
    densityCombo_ = new QComboBox; densityCombo_->addItems({"Sparse", "Dense"});
    rForm->addRow("Vertices:", randVertSpin_);
    rForm->addRow("Density:", densityCombo_);
    QPushButton* genBtn = new QPushButton("Generate Random");
    connect(genBtn, &QPushButton::clicked, this, &MainWindow::onGenerateRandom);
    lLayout->addWidget(randBox);
    lLayout->addWidget(genBtn);

    QGroupBox* manBox = new QGroupBox("Manual Edge Input");
    QVBoxLayout* mBoxL = new QVBoxLayout(manBox);
    manVertSpin_ = new QSpinBox; manVertSpin_->setRange(2, 50);
    edgeInput_ = new QPlainTextEdit;
    edgeInput_->setPlaceholderText("Format: src dst weight\n0 1 4\n1 2 3\n...");
    edgeInput_->setMaximumHeight(100);
    QPushButton* loadBtn = new QPushButton("Load Edge List");
    connect(loadBtn, &QPushButton::clicked, this, &MainWindow::onLoadManual);
    mBoxL->addWidget(new QLabel("Vertices:"));
    mBoxL->addWidget(manVertSpin_);
    mBoxL->addWidget(edgeInput_);
    mBoxL->addWidget(loadBtn);
    lLayout->addWidget(manBox);

    // Algorithm selector — all 7 algorithms exposed
    QGroupBox* algoBox = new QGroupBox("Algorithm Selection");
    QVBoxLayout* algoLayout = new QVBoxLayout(algoBox);
    algoCombo_ = new QComboBox;
    algoCombo_->addItems({
        "BFS  —  Breadth-First Search",
        "DFS  —  Depth-First Search",
        "Dijkstra  —  Single Source SP",
        "Bellman-Ford  —  Single Source SP",
        "Kruskal  —  Minimum Spanning Tree",
        "Prim's  —  Minimum Spanning Tree",
        "Floyd-Warshall  —  All-Pairs SP"
    });
    speedSpin_ = new QSpinBox; speedSpin_->setRange(50, 2000); speedSpin_->setValue(300);
    startNodeSpin_ = new QSpinBox; startNodeSpin_->setRange(0, 49); startNodeSpin_->setValue(0);
    algoLayout->addWidget(algoCombo_);
    algoLayout->addWidget(new QLabel("Start Node:"));
    algoLayout->addWidget(startNodeSpin_);
    algoLayout->addWidget(new QLabel("Step Delay (ms):"));
    algoLayout->addWidget(speedSpin_);
    lLayout->addWidget(algoBox);

    runBtn_ = new QPushButton("▶  Run Animation");
    runBtn_->setStyleSheet("background:#1a4731; color:white; font-weight:bold; padding:6px;");
    connect(runBtn_, &QPushButton::clicked, this, &MainWindow::onRunAlgorithm);
    lLayout->addWidget(runBtn_);
    lLayout->addStretch();

    // ── Center Display Panel ─────────────────────────────────────────────────
    QWidget* centerPanel = new QWidget; QVBoxLayout* cLayout = new QVBoxLayout(centerPanel);
    canvas_ = new GraphCanvas;
    logConsole_ = new QPlainTextEdit; logConsole_->setReadOnly(true); logConsole_->setMaximumHeight(130);
    logConsole_->setStyleSheet("font-family: monospace; font-size: 11px;");
    cLayout->addWidget(canvas_, 4);
    cLayout->addWidget(logConsole_, 1);

    // ── Right Dashboard Panel ─────────────────────────────────────────────────
    QWidget* rightPanel = new QWidget; QVBoxLayout* rLayout = new QVBoxLayout(rightPanel);
    QGroupBox* statsBox = new QGroupBox("Live Statistics");
    QVBoxLayout* sLayout = new QVBoxLayout(statsBox);
    lblAlgoName_   = new QLabel("Algorithm: —");
    lblComplexity_ = new QLabel("Complexity: —");
    lblVerts_      = new QLabel("V: 0");
    lblEdges_      = new QLabel("E: 0");
    lblTime_       = new QLabel("Time: — µs");
    lblVisits_     = new QLabel("Node Visits: —");
    lblRelax_      = new QLabel("Relaxations/Ops: —");
    lblCompare_    = new QLabel("Comparisons: —");
    for (QLabel* lbl : {lblAlgoName_, lblComplexity_, lblVerts_, lblEdges_,
                         lblTime_, lblVisits_, lblRelax_, lblCompare_}) {
        lbl->setWordWrap(true);
        sLayout->addWidget(lbl);
    }
    rLayout->addWidget(statsBox);

    QGroupBox* benchBox = new QGroupBox("Benchmark Mode");
    QVBoxLayout* bLayout = new QVBoxLayout(benchBox);
    benchSpin_ = new QSpinBox; benchSpin_->setRange(10, 5000); benchSpin_->setValue(500);
    QPushButton* benchBtn = new QPushButton("Run Large-Scale Benchmark");
    connect(benchBtn, &QPushButton::clicked, this, &MainWindow::onBenchmarkMode);
    bLayout->addWidget(new QLabel("Graph Size (vertices):"));
    bLayout->addWidget(benchSpin_);
    bLayout->addWidget(benchBtn);
    rLayout->addWidget(benchBox);
    rLayout->addStretch();

    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(centerPanel, 3);
    mainLayout->addWidget(rightPanel, 1);

    connect(&animTimer_, &QTimer::timeout, this, &MainWindow::onTimerTick);
}

void MainWindow::onGenerateRandom() {
    graph_.generateRandom(randVertSpin_->value(), densityCombo_->currentIndex() == 1);
    canvas_->setGraph(&graph_);
    lblVerts_->setText(QString("V: %1").arg(graph_.numVertices()));
    lblEdges_->setText(QString("E: %1").arg(graph_.numEdges()));
    // Clamp start node spinner to valid range
    startNodeSpin_->setMaximum(std::max(0, graph_.numVertices() - 1));
    logConsole_->appendPlainText(QString("Generated random graph: %1 vertices, %2 edges")
        .arg(graph_.numVertices()).arg(graph_.numEdges()));
}

void MainWindow::onLoadManual() {
    QString err = graph_.parseEdgeList(edgeInput_->toPlainText(), manVertSpin_->value());
    if (!err.isEmpty()) {
        logConsole_->appendPlainText("Error: " + err);
        return;
    }
    canvas_->setGraph(&graph_);
    lblVerts_->setText(QString("V: %1").arg(graph_.numVertices()));
    lblEdges_->setText(QString("E: %1").arg(graph_.numEdges()));
    startNodeSpin_->setMaximum(std::max(0, graph_.numVertices() - 1));
    logConsole_->appendPlainText(QString("Loaded custom graph: %1 vertices, %2 edges")
        .arg(graph_.numVertices()).arg(graph_.numEdges()));
}

void MainWindow::onRunAlgorithm() {
    if (graph_.numVertices() == 0) {
        logConsole_->appendPlainText("No graph loaded. Generate or load a graph first.");
        return;
    }
    canvas_->resetColors();
    animTimer_.stop();
    logConsole_->clear();

    AlgorithmRunner::Algorithm a = indexToAlgo(algoCombo_->currentIndex());
    int startNode = startNodeSpin_->value();
    if (startNode >= graph_.numVertices()) startNode = 0;

    runner_.prepareAnimation(graph_, a, startNode);
    logConsole_->appendPlainText(QString("Starting %1 from node %2...")
        .arg(algoCombo_->currentText()).arg(startNode));
    runBtn_->setEnabled(false);
    animTimer_.start(speedSpin_->value());
}

void MainWindow::onTimerTick() {
    if (!runner_.hasNextStep()) { animTimer_.stop(); runBtn_->setEnabled(true); return; }
    AnimStep step = runner_.nextStep();
    canvas_->applyStep(step);
    if (!step.logMsg.isEmpty()) logConsole_->appendPlainText(step.logMsg);
    if (step.type == StepType::Done) {
        animTimer_.stop();
        runBtn_->setEnabled(true);
        AlgoMetrics m = runner_.metrics();
        lblAlgoName_  ->setText("Algorithm: " + m.algorithmName);
        lblComplexity_->setText("Complexity: " + m.complexityLabel);
        lblTime_      ->setText(QString("Time: %1 µs").arg(m.executionTimeMicros));
        lblVisits_    ->setText(QString("Node Visits: %1").arg(m.nodeVisits));
        lblRelax_     ->setText(QString("Relaxations/Ops: %1").arg(m.edgeRelaxations));
        lblCompare_   ->setText(QString("Comparisons: %1").arg(m.comparisons));
    }
}

void MainWindow::onBenchmarkMode() {
    GraphEngine bGraph;
    bGraph.generateRandom(benchSpin_->value(), false);
    AlgorithmRunner::Algorithm a = indexToAlgo(algoCombo_->currentIndex());
    AlgoMetrics m = runner_.benchmark(bGraph, a, 0);
    lblAlgoName_  ->setText("Algorithm: " + m.algorithmName);
    lblComplexity_->setText("Complexity: " + m.complexityLabel);
    lblTime_      ->setText(QString("Time: %1 µs").arg(m.executionTimeMicros));
    lblVisits_    ->setText(QString("Node Visits: %1").arg(m.nodeVisits));
    lblRelax_     ->setText(QString("Relaxations/Ops: %1").arg(m.edgeRelaxations));
    lblCompare_   ->setText(QString("Comparisons: %1").arg(m.comparisons));
    logConsole_->appendPlainText(QString("Benchmark [%1] on %2-vertex graph: %3 µs")
        .arg(m.algorithmName).arg(benchSpin_->value()).arg(m.executionTimeMicros));
}
