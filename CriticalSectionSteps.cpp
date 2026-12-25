#include "CriticalSection.h"

#include <algorithm>

namespace syncsim {

void CriticalSectionEngine::finishStep(SyncProcess& process) {
    if (process.state == PState::Running) {
        process.state = PState::Ready;
    }
}

std::string CriticalSectionEngine::runNone(SyncProcess& process) {
    const int line = process.pc;
    process.insideCritical = true;
    if (line == 0) {
        process.registerValue = counter_;
    } else if (line == 1) {
        ++process.registerValue;
    } else if (line == 2) {
        counter_ = process.registerValue;
        process.insideCritical = false;
        process.state = PState::Terminated;
    } else {
        process.state = PState::Terminated;
        process.insideCritical = false;
        return process.name + ": finished.";
    }
    ++process.pc;
    if (line == 0) {
        ++process.criticalEntries;
    }
    finishStep(process);
    return process.name + ": " + process.code[static_cast<std::size_t>(line)];
}

std::string CriticalSectionEngine::runPeterson(SyncProcess& process) {
    const int index = process.pid - 1;
    const int other = 1 - index;
    if (process.pc == 0) {
        flags_[static_cast<std::size_t>(index)] = true;
        ++process.pc;
        finishStep(process);
        return process.name + ": flag[i] = true";
    }
    if (process.pc == 1) {
        turn_ = other;
        ++process.pc;
        finishStep(process);
        return process.name + ": turn = j";
    }
    if (process.pc == 2) {
        if (flags_[static_cast<std::size_t>(other)] && turn_ == other) {
            ++process.spinSteps;
            finishStep(process);
            return process.name + ": while condition true (spin)";
        }
        ++process.pc;
        finishStep(process);
        return process.name + ": while condition false";
    }
    if (process.pc >= 3 && process.pc <= 5) {
        return runCriticalLine(process, 6);
    }
    if (process.pc == 6) {
        flags_[static_cast<std::size_t>(index)] = false;
        process.insideCritical = false;
        ++process.pc;
        finishStep(process);
        return process.name + ": flag[i] = false";
    }
    process.state = PState::Terminated;
    return process.name + ": remainder section; finished.";
}

std::string CriticalSectionEngine::runHardwareLock(SyncProcess& process) {
    if (process.pc == 0) {
        const int oldValue = lock_;
        lock_ = 1;
        if (mode_ == CriticalMode::TestAndSet) {
            if (oldValue == 1) {
                ++process.spinSteps;
                finishStep(process);
                return process.name + ": test_and_set returned true (spin)";
            }
            ++process.pc;
            finishStep(process);
            return process.name + ": test_and_set acquired lock";
        }
        if (oldValue != 0) {
            lock_ = oldValue;
            ++process.spinSteps;
            finishStep(process);
            return process.name + ": compare_and_swap failed (spin)";
        }
        ++process.pc;
        finishStep(process);
        return process.name + ": compare_and_swap acquired lock";
    }
    if (process.pc >= 1 && process.pc <= 3) {
        return runCriticalLine(process, 4);
    }
    if (process.pc == 4) {
        lock_ = 0;
        process.insideCritical = false;
        ++process.pc;
        finishStep(process);
        return process.name + ": lock released";
    }
    process.state = PState::Terminated;
    return process.name + ": remainder section; finished.";
}

std::string CriticalSectionEngine::runSemaphore(SyncProcess& process) {
    if (process.pc == 0) {
        if (std::find(semaphoreQueue_.begin(), semaphoreQueue_.end(),
                      process.pid) != semaphoreQueue_.end()) {
            process.state = PState::Waiting;
            return process.name + ": wait(mutex) -> BLOCKED";
        }
        const int owners = countSemaphoreOwners();
        if (owners >= initialSemaphore_) {
            semaphoreQueue_.push_back(process.pid);
            process.state = PState::Waiting;
            queues_.clear();
            queues_.push_back({"mutex", semaphoreQueue_});
            return process.name + ": wait(mutex) -> BLOCKED";
        }
        ++process.pc;
        process.insideCritical = true;
        ++process.criticalEntries;
        finishStep(process);
        return process.name + ": wait(mutex) -> granted";
    }
    if (process.pc >= 1 && process.pc <= 3) {
        return runCriticalLine(process, 4);
    }
    if (process.pc == 4) {
        process.insideCritical = false;
        ++process.pc;
        if (!semaphoreQueue_.empty()) {
            const int wakePid = semaphoreQueue_.front();
            semaphoreQueue_.erase(semaphoreQueue_.begin());
            SyncProcess& waiting = findProcess(wakePid);
            ++waiting.pc;
            waiting.insideCritical = true;
            waiting.state = PState::Ready;
            ++waiting.criticalEntries;
        }
        finishStep(process);
        return process.name + ": signal(mutex)";
    }
    process.state = PState::Terminated;
    return process.name + ": remainder section; finished.";
}

std::string CriticalSectionEngine::runCriticalLine(SyncProcess& process,
                                                   int unlockPc) {
    if (!process.insideCritical) {
        process.insideCritical = true;
        ++process.criticalEntries;
    }
    const int line = process.pc;
    if (line == unlockPc - 3) {
        process.registerValue = counter_;
    } else if (line == unlockPc - 2) {
        ++process.registerValue;
    } else if (line == unlockPc - 1) {
        counter_ = process.registerValue;
    }
    ++process.pc;
    finishStep(process);
    return process.name + ": " +
           process.code[static_cast<std::size_t>(line)];
}

} // namespace syncsim
