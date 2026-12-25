#include "SyncSimulationPage.h"

#include "CodePanel.h"
#include "CriticalSectionView.h"
#include "VariablePanel.h"

#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

namespace syncsim {

void SyncSimulationPage::resetSimulation() {
    timer_->stop();
    variableFlashTimer_->stop();
    script_.clear();
    scriptIndex_ = 0;
    lastPid_ = 0;
    CriticalMode mode = CriticalMode::Peterson;
    int processes = 2;
    int semaphore = 1;
    if (kind_ == Kind::Race) {
        static const CriticalMode modes[] = {
            CriticalMode::None, CriticalMode::Peterson,
            CriticalMode::TestAndSet, CriticalMode::CompareAndSwap,
            CriticalMode::SemaphoreMutex
        };
        mode = modes[modeCombo_->currentIndex()];
    } else if (kind_ == Kind::Hardware) {
        mode = modeCombo_->currentIndex() == 0
                   ? CriticalMode::TestAndSet
                   : CriticalMode::CompareAndSwap;
    } else if (kind_ == Kind::Semaphore) {
        mode = CriticalMode::SemaphoreMutex;
        semaphore = semaphoreSpin_->value();
        processes = 3;
    }
    engine_.reset(mode, semaphore, processes);
    random_.seed(static_cast<quint32>(seedSpin_->value()));
    eventLog_->clear();
    refresh();
    appendEvent("Simulation reset.");
}

void SyncSimulationPage::refresh() {
    for (std::size_t i = 0; i < codePanels_.size(); ++i) {
        codePanels_[i]->setProcess(engine_.proc(static_cast<int>(i) + 1));
        processButtons_[i]->setEnabled(engine_.isRunnable(static_cast<int>(i) + 1));
    }
    std::vector<SyncProcess> processes;
    for (int pid = 1; pid <= engine_.processCount(); ++pid) {
        processes.push_back(engine_.proc(pid));
    }
    graphic_->setProcesses(processes, engine_.violation());
    variables_->setVariables(engine_.variables());
    updateQueueList();
    updateStatus();
}

void SyncSimulationPage::updateStatus() {
    if (engine_.violation()) {
        QString message = QString::fromStdString(engine_.statusMessage());
        if (kind_ == Kind::Race) {
            message += QString("\nExpected counter = 2, actual = %1")
                           .arg(engine_.counter());
        }
        statusBanner_->setText(message);
        statusBanner_->setStyleSheet("background:#fee2e2;color:#991b1b;border:1px solid "
                                     "#fca5a5;border-radius:8px;padding:8px;font-weight:700;");
    } else {
        QString message;
        if (kind_ == Kind::Race) {
            message = QString("Expected counter = 2, actual = %1")
                          .arg(engine_.counter());
        } else {
            message = QString::fromStdString(engine_.statusMessage());
        }
        statusBanner_->setText(message);
        statusBanner_->setStyleSheet("background:#dcfce7;color:#166534;border:1px solid "
                                     "#86efac;border-radius:8px;padding:8px;font-weight:700;");
    }
    if (requirementsLabel_) {
        requirementsLabel_->setText(
            QString("Requirements observed\n%1 Mutual exclusion\n✓ Progress (display only)\n"
                    "✓ Bounded waiting (display only)")
                .arg(engine_.violation() ? "✗" : "✓"));
    }
}

void SyncSimulationPage::updateQueueList() {
    queueList_->clear();
    for (const SyncQueue& queue : engine_.queues()) {
        QString line = QString::fromStdString(queue.name) + ": ";
        if (queue.pids.empty()) {
            line += "(empty)";
        } else {
            for (std::size_t i = 0; i < queue.pids.size(); ++i) {
                if (i > 0) {
                    line += " → ";
                }
                line += QString("P%1").arg(queue.pids[i]);
            }
        }
        queueList_->addItem(line);
    }
    if (queueList_->count() == 0) {
        queueList_->addItem("No blocked processes");
    }
}

void SyncSimulationPage::appendEvent(const QString& event) {
    eventLog_->addItem(event);
    eventLog_->scrollToBottom();
}

void SyncSimulationPage::stepProcess(int pid) {
    if (!engine_.isRunnable(pid)) {
        return;
    }
    appendEvent(QString::fromStdString(engine_.step(pid)));
    lastPid_ = pid;
    refresh();
    variableFlashTimer_->start(1000);
}

bool SyncSimulationPage::stepAutomatically() {
    const int pid = chooseRunnablePid();
    if (pid == 0) {
        return false;
    }
    stepProcess(pid);
    return true;
}

int SyncSimulationPage::chooseRunnablePid() {
    std::vector<int> runnable;
    for (int pid = 1; pid <= engine_.processCount(); ++pid) {
        if (engine_.isRunnable(pid)) {
            runnable.push_back(pid);
        }
    }
    if (runnable.empty() || interleavingCombo_->currentIndex() == 0) {
        return 0;
    }
    if (interleavingCombo_->currentIndex() == 2) {
        return runnable[static_cast<std::size_t>(
            random_.bounded(static_cast<quint32>(runnable.size())))];
    }
    for (int offset = 1; offset <= engine_.processCount(); ++offset) {
        const int candidate = (lastPid_ + offset - 1) %
                                  engine_.processCount() +
                              1;
        if (engine_.isRunnable(candidate)) {
            return candidate;
        }
    }
    return 0;
}

void SyncSimulationPage::runLostUpdateScript() {
    if (modeCombo_->currentIndex() != 0) {
        modeCombo_->setCurrentIndex(0);
    } else {
        resetSimulation();
    }
    script_ = {1, 2, 1, 2, 1, 2};
    scriptIndex_ = 0;
    setPlaybackInterval();
    timer_->start();
}

void SyncSimulationPage::setPlaybackInterval() {
    timer_->setInterval(static_cast<int>(1000.0 / speed_));
}

} // namespace syncsim
