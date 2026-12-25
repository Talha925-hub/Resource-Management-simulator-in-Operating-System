#pragma once

#include "core/sync/CriticalSection.h"

#include <QRandomGenerator>
#include <QWidget>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSlider;
class QSpinBox;
class QTimer;
class QVBoxLayout;

namespace syncsim {

class CodePanel;
class CriticalSectionView;
class VariablePanel;

class SyncSimulationPage final : public QWidget {
public:
    enum class Kind { Race, Peterson, Hardware, Semaphore };

    explicit SyncSimulationPage(Kind kind, QWidget* parent = nullptr);

private:
    void resetSimulation();
    void refresh();
    void updateStatus();
    void updateQueueList();
    void appendEvent(const QString& event);
    void stepProcess(int pid);
    bool stepAutomatically();
    int chooseRunnablePid();
    void runLostUpdateScript();
    void setPlaybackInterval();

    Kind kind_;
    CriticalSectionEngine engine_;
    QComboBox* modeCombo_ = nullptr;
    QComboBox* interleavingCombo_ = nullptr;
    QSpinBox* seedSpin_ = nullptr;
    QSpinBox* semaphoreSpin_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QLabel* statusBanner_ = nullptr;
    QLabel* requirementsLabel_ = nullptr;
    QLabel* observeLabel_ = nullptr;
    QListWidget* queueList_ = nullptr;
    QListWidget* eventLog_ = nullptr;
    VariablePanel* variables_ = nullptr;
    CriticalSectionView* graphic_ = nullptr;
    std::vector<CodePanel*> codePanels_;
    std::vector<QPushButton*> processButtons_;
    QTimer* timer_ = nullptr;
    QTimer* variableFlashTimer_ = nullptr;
    QRandomGenerator random_;
    std::vector<int> script_;
    std::size_t scriptIndex_ = 0;
    int lastPid_ = 0;
    double speed_ = 1.0;
};

} // namespace syncsim
