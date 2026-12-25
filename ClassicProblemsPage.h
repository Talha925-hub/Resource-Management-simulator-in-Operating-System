#pragma once

#include "core/sync/DiningPhilosophers.h"
#include "core/sync/ProducerConsumer.h"
#include "core/sync/ReadersWriters.h"

#include <QRandomGenerator>
#include <QWidget>

#include <vector>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QTimer;
class QVBoxLayout;

namespace syncsim {

class BufferView;
class CodePanel;
class DatabaseView;
class PhilosophersView;
class VariablePanel;

class ClassicProblemsPage final : public QWidget {
public:
    explicit ClassicProblemsPage(QWidget* parent = nullptr);

private:
    SyncEngine* currentEngine();
    void configureModes();
    void resetSimulation();
    void rebuildCodePanels();
    void refresh();
    void refreshQueues();
    void updateStatus();
    void stepProcess(int pid);
    bool stepAutomatically();
    int chooseRunnablePid();
    void runDeadlockDetector();
    void appendEvent(const QString& event);
    void setPlaybackInterval();

    ProducerConsumerEngine producer_;
    ReadersWritersEngine readers_;
    DiningPhilosophersEngine dining_;
    QComboBox* scenarioCombo_ = nullptr;
    QComboBox* modeCombo_ = nullptr;
    QComboBox* interleavingCombo_ = nullptr;
    QSpinBox* seedSpin_ = nullptr;
    QPushButton* detectorButton_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QLabel* statusBanner_ = nullptr;
    QLabel* detectorResult_ = nullptr;
    QLabel* observeLabel_ = nullptr;
    QListWidget* queueList_ = nullptr;
    QListWidget* eventLog_ = nullptr;
    VariablePanel* variables_ = nullptr;
    QStackedWidget* graphicStack_ = nullptr;
    BufferView* bufferView_ = nullptr;
    DatabaseView* databaseView_ = nullptr;
    PhilosophersView* philosophersView_ = nullptr;
    QWidget* codeContainer_ = nullptr;
    QVBoxLayout* codeLayout_ = nullptr;
    std::vector<CodePanel*> codePanels_;
    std::vector<QPushButton*> processButtons_;
    QTimer* timer_ = nullptr;
    QTimer* variableFlashTimer_ = nullptr;
    std::vector<SyncVariable> flashVariables_;
    QRandomGenerator random_;
    int lastPid_ = 0;
    double speed_ = 1.0;
};

} // namespace syncsim
