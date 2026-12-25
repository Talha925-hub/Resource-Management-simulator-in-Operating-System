#include "ClassicProblemsPage.h"

#include "BufferView.h"
#include "CodePanel.h"
#include "DatabaseView.h"
#include "PhilosophersView.h"
#include "VariablePanel.h"

#include "core/DeadlockDetector.h"
#include "core/ResourceManager.h"

#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>

#include <algorithm>

namespace syncsim {

void ClassicProblemsPage::refresh() {
    SyncEngine* engine = currentEngine();
    for (std::size_t i = 0; i < codePanels_.size(); ++i) {
        const int pid = static_cast<int>(i) + 1;
        codePanels_[i]->setProcess(engine->proc(pid));
        processButtons_[i]->setEnabled(engine->isRunnable(pid));
    }
    variables_->setVariables(variableFlashTimer_->isActive()
                                 ? flashVariables_ : engine->variables());
    refreshQueues();
    updateStatus();
    if (scenarioCombo_->currentIndex() == 0) {
        bufferView_->setItems(producer_.buffer(), producer_.violation());
    } else if (scenarioCombo_->currentIndex() == 1) {
        std::vector<int> activeReaders;
        for (int pid = 1; pid <= 3; ++pid) {
            if (readers_.proc(pid).insideCritical) activeReaders.push_back(pid);
        }
        databaseView_->setAccess(activeReaders, readers_.writerInside());
    } else {
        philosophersView_->setEngine(&dining_);
    }
}

void ClassicProblemsPage::refreshQueues() {
    queueList_->clear();
    for (const SyncQueue& queue : currentEngine()->queues()) {
        QString line = QString::fromStdString(queue.name) + ": ";
        if (queue.pids.empty()) {
            line += "(empty)";
        } else {
            for (std::size_t i = 0; i < queue.pids.size(); ++i) {
                if (i) line += " → ";
                line += QString("P%1").arg(queue.pids[i]);
            }
        }
        queueList_->addItem(line);
    }
    if (queueList_->count() == 0) queueList_->addItem("No blocked processes");
}

void ClassicProblemsPage::updateStatus() {
    SyncEngine* engine = currentEngine();
    QString message;
    if (engine->violation()) {
        message = QString::fromStdString(engine->statusMessage());
        statusBanner_->setStyleSheet("background:#fee2e2;color:#991b1b;border:1px solid "
                                     "#fca5a5;border-radius:8px;padding:7px;font-weight:700;");
    } else {
        message = QString::fromStdString(engine->statusMessage());
        statusBanner_->setStyleSheet("background:#dcfce7;color:#166534;border:1px solid "
                                     "#86efac;border-radius:8px;padding:7px;font-weight:700;");
    }
    statusBanner_->setText(message);
}

void ClassicProblemsPage::stepProcess(int pid) {
    SyncEngine* engine = currentEngine();
    if (!engine->isRunnable(pid)) return;
    const std::vector<SyncVariable> previous = engine->variables();
    appendEvent(QString::fromStdString(engine->step(pid)));
    lastPid_ = pid;
    flashVariables_ = engine->variables();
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

bool ClassicProblemsPage::stepAutomatically() {
    const int pid = chooseRunnablePid();
    if (pid == 0) return false;
    stepProcess(pid);
    return true;
}

int ClassicProblemsPage::chooseRunnablePid() {
    SyncEngine* engine = currentEngine();
    std::vector<int> runnable;
    for (int pid = 1; pid <= engine->processCount(); ++pid) {
        if (engine->isRunnable(pid)) runnable.push_back(pid);
    }
    if (runnable.empty() || interleavingCombo_->currentIndex() == 0) return 0;
    if (interleavingCombo_->currentIndex() == 2) {
        return runnable[static_cast<std::size_t>(
            random_.bounded(static_cast<quint32>(runnable.size())))];
    }
    for (int offset = 1; offset <= engine->processCount(); ++offset) {
        const int candidate = (lastPid_ + offset - 1) %
                                  engine->processCount() +
                              1;
        if (engine->isRunnable(candidate)) return candidate;
    }
    return 0;
}

void ClassicProblemsPage::runDeadlockDetector() {
    ResourceManager temporary;
    std::vector<Process> processes;
    for (int pid = 1; pid <= 5; ++pid) processes.push_back({pid, 0, 1});
    temporary.syncProcesses(processes);
    std::string error;
    for (int fork = 0; fork < 5; ++fork) {
        if (!temporary.addResource("Chopstick" + std::to_string(fork), 1, error)) {
            detectorResult_->setText(QString::fromStdString(error));
            return;
        }
    }
    const auto& owners = dining_.chopstickOwners();
    for (int fork = 0; fork < 5; ++fork) {
        const int pid = owners[static_cast<std::size_t>(fork)];
        if (pid > 0 &&
            temporary.request(pid, fork, 1, error) != ResourceManager::Outcome::Granted) {
            detectorResult_->setText(QString::fromStdString(error));
            return;
        }
    }
    for (int pid = 1; pid <= 5; ++pid) {
        const int waitingFork = dining_.waitingChopstick(pid);
        if (waitingFork >= 0) temporary.request(pid, waitingFork, 1, error);
    }

    const DeadlockResult result = DeadlockDetector::detect(temporary);
    if (!result.deadlock) {
        detectorResult_->setText("Detector: no deadlock found.");
        detectorResult_->setStyleSheet("background:#dcfce7;color:#166534;padding:7px;");
        return;
    }
    QString text = "Detector: deadlock among ";
    for (std::size_t i = 0; i < result.pids.size(); ++i) {
        if (i) text += ", ";
        text += QString("P%1").arg(result.pids[i]);
    }
    detectorResult_->setText(text);
    detectorResult_->setStyleSheet("background:#fee2e2;color:#991b1b;padding:7px;");
}

void ClassicProblemsPage::appendEvent(const QString& event) {
    eventLog_->addItem(event);
    eventLog_->scrollToBottom();
}

void ClassicProblemsPage::setPlaybackInterval() {
    timer_->setInterval(static_cast<int>(1000.0 / speed_));
}

} // namespace syncsim
