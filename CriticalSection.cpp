#include "CriticalSection.h"

#include <algorithm>
#include <stdexcept>

namespace syncsim {

CriticalSectionEngine::CriticalSectionEngine(CriticalMode mode,
                                             int semaphoreInitial,
                                             int processCount)
    : mode_(mode),
      initialSemaphore_(semaphoreInitial),
      processCount_(processCount) {
    reset();
}

void CriticalSectionEngine::reset() {
    if (processCount_ < 1 ||
        (processCount_ > 2 && mode_ != CriticalMode::SemaphoreMutex)) {
        throw std::invalid_argument("This critical-section mode supports two processes.");
    }
    if (processCount_ < 1 || initialSemaphore_ < 1) {
        throw std::invalid_argument("Process count and semaphore value must be positive.");
    }

    counter_ = 0;
    lock_ = 0;
    turn_ = 0;
    flags_.assign(static_cast<std::size_t>(processCount_), false);
    processes_.clear();
    semaphoreQueue_.clear();
    variables_.clear();
    queues_.clear();
    violation_ = false;
    statusMessage_ = "Mutual exclusion preserved.";

    for (int i = 0; i < processCount_; ++i) {
        SyncProcess process;
        process.pid = i + 1;
        process.name = "P" + std::to_string(process.pid);
        process.state = PState::Ready;
        if (mode_ == CriticalMode::None) {
            process.code = {"R = counter", "R = R + 1", "counter = R"};
            process.criticalLines = {0, 1, 2};
        } else if (mode_ == CriticalMode::Peterson) {
            process.code = {
                "flag[i] = true", "turn = j", "while (flag[j] && turn == j)",
                "R = counter", "R = R + 1", "counter = R",
                "flag[i] = false", "remainder section"
            };
            process.criticalLines = {3, 4, 5};
        } else if (mode_ == CriticalMode::TestAndSet) {
            process.code = {
                "while (test_and_set(&lock))", "R = counter", "R = R + 1",
                "counter = R", "lock = false", "remainder section"
            };
            process.criticalLines = {1, 2, 3};
        } else if (mode_ == CriticalMode::CompareAndSwap) {
            process.code = {
                "while (compare_and_swap(&lock, 0, 1) != 0)",
                "R = counter", "R = R + 1", "counter = R",
                "lock = 0", "remainder section"
            };
            process.criticalLines = {1, 2, 3};
        } else {
            process.code = {
                "wait(mutex)", "R = counter", "R = R + 1",
                "counter = R", "signal(mutex)", "remainder section"
            };
            process.criticalLines = {1, 2, 3};
        }
        processes_.push_back(process);
    }
    refreshVariables();
}

void CriticalSectionEngine::reset(CriticalMode mode, int semaphoreInitial,
                                  int processCount) {
    mode_ = mode;
    initialSemaphore_ = semaphoreInitial;
    processCount_ = processCount;
    reset();
}

int CriticalSectionEngine::processCount() const {
    return processCount_;
}

bool CriticalSectionEngine::isRunnable(int pid) const {
    const SyncProcess& process = findProcess(pid);
    return process.state == PState::Ready || process.state == PState::Running;
}

std::string CriticalSectionEngine::step(int pid) {
    SyncProcess& process = findProcess(pid);
    if (!isRunnable(pid)) {
        throw std::invalid_argument("The selected process is not runnable.");
    }

    for (SyncVariable& variable : variables_) {
        variable.changed = false;
    }
    process.state = PState::Running;

    std::string message;
    switch (mode_) {
    case CriticalMode::None:
        message = runNone(process);
        break;
    case CriticalMode::Peterson:
        message = runPeterson(process);
        break;
    case CriticalMode::TestAndSet:
    case CriticalMode::CompareAndSwap:
        message = runHardwareLock(process);
        break;
    case CriticalMode::SemaphoreMutex:
        message = runSemaphore(process);
        break;
    }

    checkViolation();
    refreshVariables();
    if (mode_ == CriticalMode::SemaphoreMutex) {
        queues_.clear();
        queues_.push_back({"mutex", semaphoreQueue_});
    } else {
        queues_.clear();
    }
    return message;
}

const SyncProcess& CriticalSectionEngine::proc(int pid) const {
    return findProcess(pid);
}

const std::vector<SyncVariable>& CriticalSectionEngine::variables() const {
    return variables_;
}

const std::vector<SyncQueue>& CriticalSectionEngine::queues() const {
    return queues_;
}

bool CriticalSectionEngine::violation() const {
    return violation_;
}

std::string CriticalSectionEngine::statusMessage() const {
    return statusMessage_;
}

CriticalMode CriticalSectionEngine::mode() const {
    return mode_;
}

int CriticalSectionEngine::counter() const {
    return counter_;
}

int CriticalSectionEngine::semaphoreValue() const {
    return initialSemaphore_ - countSemaphoreOwners();
}

int CriticalSectionEngine::countSemaphoreOwners() const {
    return static_cast<int>(std::count_if(
        processes_.begin(), processes_.end(),
        [](const SyncProcess& process) { return process.insideCritical; }));
}

SyncProcess& CriticalSectionEngine::findProcess(int pid) {
    for (SyncProcess& process : processes_) {
        if (process.pid == pid) {
            return process;
        }
    }
    throw std::out_of_range("Unknown process id.");
}

const SyncProcess& CriticalSectionEngine::findProcess(int pid) const {
    for (const SyncProcess& process : processes_) {
        if (process.pid == pid) {
            return process;
        }
    }
    throw std::out_of_range("Unknown process id.");
}

void CriticalSectionEngine::refreshVariables() {
    const std::vector<SyncVariable> oldVariables = variables_;
    variables_.clear();
    variables_.push_back({"counter", std::to_string(counter_), false});
    for (const SyncProcess& process : processes_) {
        variables_.push_back({"R" + std::to_string(process.pid),
                              process.registerValue == -1
                                  ? "-"
                                  : std::to_string(process.registerValue),
                              false});
    }

    if (mode_ == CriticalMode::Peterson) {
        for (int i = 0; i < processCount_; ++i) {
            variables_.push_back({"flag[" + std::to_string(i) + "]",
                                  flags_[static_cast<std::size_t>(i)] ? "true" : "false",
                                  false});
        }
        variables_.push_back({"turn", std::to_string(turn_), false});
    } else if (mode_ == CriticalMode::TestAndSet ||
               mode_ == CriticalMode::CompareAndSwap) {
        variables_.push_back({"lock", std::to_string(lock_), false});
    } else if (mode_ == CriticalMode::SemaphoreMutex) {
        variables_.push_back({"mutex", std::to_string(semaphoreValue()), false});
    }

    for (SyncVariable& variable : variables_) {
        const auto old = std::find_if(
            oldVariables.begin(), oldVariables.end(),
            [&variable](const SyncVariable& item) { return item.name == variable.name; });
        if (old == oldVariables.end() || old->value != variable.value) {
            variable.changed = true;
        }
    }
}

void CriticalSectionEngine::checkViolation() {
    std::vector<int> inside;
    for (const SyncProcess& process : processes_) {
        if (process.insideCritical) {
            inside.push_back(process.pid);
        }
    }
    if (inside.size() > 1) {
        violation_ = true;
        statusMessage_ = "MUTUAL EXCLUSION VIOLATED: P" +
                         std::to_string(inside[0]) + " and P" +
                         std::to_string(inside[1]) +
                         " inside critical section";
    }
}

} // namespace syncsim
