#pragma once

#include "core/ResourceManager.h"
#include "core/Scheduler.h"
#include "ui/GanttWidget.h"
#include "ui/SimulationStrip.h"
#include "ui/ResourceGraphWidget.h"
#include <QMainWindow>
#include <vector>

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QLabel;
class QSpinBox;
class QTableWidget;
class QTimer;
class QSlider;
class QPushButton;
class QPlainTextEdit;
class QLabel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private slots:
    void addProcess();
    void runSimulation();
    void nextStep();
    void restartSteps();
    void addResource();
    void requestResource();
    void releaseResource();
    void terminateProcess();
    void checkDeadlock();
    void resetSimulation();
    void playSimulation();
    void pauseSimulation();
    void stepSimulation();
    void showFullSimulation();
    void updateSimulationClock();
    void onSpeedChanged(int index);
private:
    void showError(const std::string& message);
    void refreshProcessTable();
    void refreshResourceControls();
    void refreshResourceTables();
    void refreshProcessAllocationTable();
    void refreshResults();
    void refreshResourceGraph();
    void addEvent(const QString& text);
    void setStateBadge(QTableWidget* table, int row, int column, const QString& text);
    void setHeaderStyle(QTableWidget* table);
    QString stateText(PState state) const;

    std::vector<Process> processes_;
    ResourceManager resources_;
    ScheduleResult schedule_;
    int step_ = -1;
    int clock_ = 0;
    QTimer* playbackTimer_ = nullptr;
    QPushButton* playButton_ = nullptr;
    QPushButton* pauseButton_ = nullptr;
    QPushButton* stepButton_ = nullptr;
    QPushButton* restartButton_ = nullptr;
    QPushButton* fullButton_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    double playbackSpeed_ = 1.0;
    SimulationStrip* simulationStrip_ = nullptr;
    ResourceGraphWidget* resourceGraph_ = nullptr;
    QPlainTextEdit* eventLog_ = nullptr;

    QSpinBox* processId_;
    QSpinBox* arrival_;
    QSpinBox* burst_;
    QComboBox* algorithm_;
    QSpinBox* quantum_;
    QTableWidget* processTable_;
    GanttWidget* gantt_;
    QTableWidget* resultsTable_;
    QLabel* avgWaiting_;
    QLabel* avgTurnaround_;

    QLineEdit* resourceName_;
    QSpinBox* resourceTotal_;
    QTableWidget* resourceTable_;
    QComboBox* resourceProcess_;
    QComboBox* resourceChoice_;
    QSpinBox* resourceCount_;
    QTableWidget* allocationTable_;
    QLabel* deadlockLabel_;
};
