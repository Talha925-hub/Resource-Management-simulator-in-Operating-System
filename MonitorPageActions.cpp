#include "MonitorPage.h"

#include "CodePanel.h"
#include "MonitorView.h"
#include "VariablePanel.h"

#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include <algorithm>

namespace syncsim {

void MonitorPage::resetSimulation() {
    timer_->stop();
    variableFlashTimer_->stop();
    flashVariables_.clear();
    engine_.reset();
    lastPid_ = 0;
    random_.seed(static_cast<quint32>(seedSpin_->value()));
    eventLog_->clear();
    refresh();
    eventLog_->addItem("Simulation reset.");
}

void MonitorPage::refresh() {
    for (int pid = 1; pid <= engine_.processCount(); ++pid) {
        const std::size_t index = static_cast<std::size_t>(pid - 1);
        codePanels_[index]->setProcess(engine_.proc(pid));
        processButtons_[index]->setEnabled(engine_.isRunnable(pid));
    }
    variables_->setVariables(variableFlashTimer_->isActive()
                                 ? flashVariables_ : engine_.variables());
    queueList_->clear();
    for (const SyncQueue& queue : engine_.queues()) {
        QString text = QString::fromStdString(queue.name) + ": ";
        if (queue.pids.empty()) {
            text += "(empty)";
        } else {
            for (std::size_t i = 0; i < queue.pids.size(); ++i) {
                if (i) text += " → ";
                text += QString("P%1").arg(queue.pids[i]);
            }
        }
        queueList_->addItem(text);
    }
    monitorView_->setEngine(&engine_);
    statusBanner_->setText(QString::fromStdString(engine_.statusMessage()));
    statusBanner_->setStyleSheet(
        engine_.violation()
            ? "background:#fee2e2;color:#991b1b;border:1px solid #fca5a5;"
              "border-radius:8px;padding:7px;font-weight:700;"
            : "background:#dcfce7;color:#166534;border:1px solid #86efac;"
              "border-radius:8px;padding:7px;font-weight:700;");
}

void MonitorPage::stepProcess(int pid) {
    if (!engine_.isRunnable(pid)) return;
    const std::vector<SyncVariable> previous = engine_.variables();
    eventLog_->addItem(QString::fromStdString(engine_.step(pid)));
    eventLog_->scrollToBottom();
    lastPid_ = pid;
    flashVariables_ = engine_.variables();
    for (SyncVariable& variable : flashVariables_) {
        const auto old = std::find_if(
            previous.begin(), previous.end(),
            [&variable](const SyncVariable& item) {
                return item.name == variable.name;
            });
        variable.changed = old == previous.end() || old->value != variable.value;
    }
    variableFlashTimer_->start(1000);
    refresh();
}

bool MonitorPage::stepAutomatically() {
    const int pid = chooseRunnablePid();
    if (pid == 0) return false;
    stepProcess(pid);
    return true;
}

int MonitorPage::chooseRunnablePid() {
    std::vector<int> runnable;
    for (int pid = 1; pid <= engine_.processCount(); ++pid) {
        if (engine_.isRunnable(pid)) runnable.push_back(pid);
    }
    if (runnable.empty() || interleavingCombo_->currentIndex() == 0) return 0;
    if (interleavingCombo_->currentIndex() == 2) {
        return runnable[static_cast<std::size_t>(
            random_.bounded(static_cast<quint32>(runnable.size())))];
    }
    for (int offset = 1; offset <= engine_.processCount(); ++offset) {
        const int candidate = (lastPid_ + offset - 1) %
                                  engine_.processCount() +
                              1;
        if (engine_.isRunnable(candidate)) return candidate;
    }
    return 0;
}

void MonitorPage::setPlaybackInterval() {
    timer_->setInterval(static_cast<int>(1000.0 / speed_));
}

} // namespace syncsim
