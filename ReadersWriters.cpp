#include "ReadersWriters.h"

#include <stdexcept>

namespace syncsim {

ReadersWritersEngine::ReadersWritersEngine() { reset(); }

void ReadersWritersEngine::reset() {
    processes_.clear();
    readerActive_.assign(3, false);
    mutex_ = SyncSemaphore(1);
    wrt_ = SyncSemaphore(1);
    readCount_ = 0;
    writerInside_ = 0;
    maximumConcurrentReaders_ = 0;
    violation_ = false;
    statusMessage_ = "Database access is synchronized.";

    for (int pid = 1; pid <= 5; ++pid) {
        SyncProcess process;
        process.pid = pid;
        process.name = "P" + std::to_string(pid);
        process.code = pid <= 3
            ? std::vector<std::string>{
                  "wait(mutex)", "readcount++", "if first: wait(wrt)",
                  "signal(mutex)", "read database", "finish read",
                  "wait(mutex)", "readcount--", "if last: signal(wrt)",
                  "signal(mutex)"}
            : std::vector<std::string>{
                  "wait(wrt)", "write database", "finish write",
                  "signal(wrt)"};
        process.criticalLines = pid <= 3 ? std::vector<int>{4, 5}
                                         : std::vector<int>{1, 2};
        processes_.push_back(process);
    }
    refresh();
}

int ReadersWritersEngine::processCount() const { return 5; }

bool ReadersWritersEngine::isRunnable(int pid) const {
    const SyncProcess& process = findProcess(pid);
    return process.state == PState::Ready || process.state == PState::Running;
}

std::string ReadersWritersEngine::step(int pid) {
    SyncProcess& process = findProcess(pid);
    if (!isRunnable(pid)) {
        throw std::invalid_argument("The selected process is not runnable.");
    }
    process.state = PState::Running;
    const std::string event = pid <= 3
        ? stepReader(process)
        : stepWriter(process);
    if (process.state == PState::Running) {
        process.state = PState::Ready;
    }
    checkViolation();
    refresh();
    return process.name + ": " + event;
}

const SyncProcess& ReadersWritersEngine::proc(int pid) const {
    return findProcess(pid);
}
const std::vector<SyncVariable>& ReadersWritersEngine::variables() const {
    return variables_;
}
const std::vector<SyncQueue>& ReadersWritersEngine::queues() const {
    return queues_;
}
bool ReadersWritersEngine::violation() const { return violation_; }
std::string ReadersWritersEngine::statusMessage() const {
    return statusMessage_;
}
int ReadersWritersEngine::readCount() const { return readCount_; }
int ReadersWritersEngine::activeReaders() const {
    int count = 0;
    for (bool active : readerActive_) {
        if (active) ++count;
    }
    return count;
}
int ReadersWritersEngine::writerInside() const { return writerInside_; }
int ReadersWritersEngine::maximumConcurrentReaders() const {
    return maximumConcurrentReaders_;
}

SyncProcess& ReadersWritersEngine::findProcess(int pid) {
    for (SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

const SyncProcess& ReadersWritersEngine::findProcess(int pid) const {
    for (const SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

void ReadersWritersEngine::refresh() {
    variables_ = {
        {"readcount", std::to_string(readCount_), false},
        {"active readers", std::to_string(activeReaders()), false},
        {"writer inside", std::to_string(writerInside_), false},
        {"mutex", std::to_string(mutex_.value()), false},
        {"wrt", std::to_string(wrt_.value()), false}
    };
    queues_ = {
        {"mutex", mutex_.waiting()},
        {"wrt", wrt_.waiting()}
    };
}

void ReadersWritersEngine::signalMutex(SyncProcess& process) {
    process.insideCritical = false;
    const int nextOwner = mutex_.signal(processes_);
    if (nextOwner != 0) {
        findProcess(nextOwner).insideCritical = true;
    }
}

void ReadersWritersEngine::signalWriter(SyncProcess&) {
    wrt_.signal(processes_);
}

void ReadersWritersEngine::checkViolation() {
    if (writerInside_ != 0 &&
        (activeReaders() != 0 || writerInside_ < 0)) {
        violation_ = true;
        statusMessage_ = "MUTUAL EXCLUSION VIOLATED: writer overlaps database access";
    } else {
        for (const SyncProcess& process : processes_) {
            if (process.pid >= 4 && process.pid != writerInside_ &&
                process.pc == 1 && process.state == PState::Running) {
                violation_ = true;
                statusMessage_ = "MUTUAL EXCLUSION VIOLATED: multiple writers";
            }
        }
    }
}

} // namespace syncsim
