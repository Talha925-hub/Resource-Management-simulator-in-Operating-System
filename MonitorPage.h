#pragma once

#include "core/sync/Monitor.h"

#include <QRandomGenerator>
#include <QWidget>

#include <vector>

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
class MonitorView;
class VariablePanel;

class MonitorPage final : public QWidget {
public:
    explicit MonitorPage(QWidget* parent = nullptr);

private:
    void resetSimulation();
    void refresh();
    void stepProcess(int pid);
    bool stepAutomatically();
    int chooseRunnablePid();
    void setPlaybackInterval();

    MonitorEngine engine_;
    QComboBox* interleavingCombo_ = nullptr;
    QSpinBox* seedSpin_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QLabel* statusBanner_ = nullptr;
    QListWidget* queueList_ = nullptr;
    QListWidget* eventLog_ = nullptr;
    VariablePanel* variables_ = nullptr;
    MonitorView* monitorView_ = nullptr;
    QVBoxLayout* codeLayout_ = nullptr;
    std::vector<CodePanel*> codePanels_;
    std::vector<QPushButton*> processButtons_;
    QTimer* timer_ = nullptr;
    QTimer* variableFlashTimer_ = nullptr;
    QRandomGenerator random_;
    std::vector<SyncVariable> flashVariables_;
    int lastPid_ = 0;
    double speed_ = 1.0;
};

} // namespace syncsim
