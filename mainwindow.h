#pragma once
#include "graphengine.h"
#include "algorithmrunner.h"
#include "graphcanvas.h"
#include <QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QSpinBox>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QPushButton>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
private slots:
    void onGenerateRandom();
    void onLoadManual();
    void onRunAlgorithm();
    void onBenchmarkMode();
    void onTimerTick();
private:
    GraphEngine graph_;
    AlgorithmRunner runner_;
    QTimer animTimer_;

    // Spinners / controls
    QSpinBox       *randVertSpin_, *manVertSpin_, *benchSpin_, *speedSpin_, *startNodeSpin_;
    QComboBox      *densityCombo_, *algoCombo_;
    QPlainTextEdit *edgeInput_, *logConsole_;
    GraphCanvas    *canvas_;
    QPushButton    *runBtn_;

    // Stats labels
    QLabel *lblAlgoName_, *lblComplexity_, *lblTime_,
           *lblVisits_,   *lblRelax_,      *lblCompare_,
           *lblVerts_,    *lblEdges_;
};
