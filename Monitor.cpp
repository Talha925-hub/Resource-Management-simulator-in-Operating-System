#include "Monitor.h"

#include <algorithm>
#include <stdexcept>

namespace syncsim {

MonitorEngine::MonitorEngine() { reset(); }

void MonitorEngine::reset() {
    processes_.clear();
    buffer_.clear();
    entryQueue_.clear();
    notFullQueue_.clear();
    notEmptyQueue_.clear();
    ownerPid_ = 0;
    nextItem_ = 1;
    violation_ = false;
    statusMessage_ = "Monitor is ready.";

    for (int pid = 1; pid <= 4; ++pid) {
        SyncProcess process;
        process.pid = pid;
        process.name = "P" + std::to_string(pid);
        process.code = pid <= 2
            ? std::vector<std::string>{
                  "enter monitor", "while full: wait(notFull)",
                  "insert(item)", "signal(notEmpty)", "exit monitor"}
            : std::vector<std::string>{
                  "enter monitor", "while empty: wait(notEmpty)",
                  "remove(item)", "signal(notFull)", "exit monitor"};
        process.criticalLines = {2};
        processes_.push_back(process);
    }
    refresh();
}

int MonitorEngine::processCount() const { return 4; }

bool MonitorEngine::isRunnable(int pid) const {
    const SyncProcess& process = findProcess(pid);
    return process.state == PState::Ready || process.state == PState::Running;
}

std::string MonitorEngine::step(int pid) {
    SyncProcess& process = findProcess(pid);
    if (!isRunnable(pid)) {
        throw std::invalid_argument("The selected process is not runnable.");
    }
    process.state = PState::Running;
    std::string event;

    if (process.pc == 0) {
        event = enter(process);
    } else if (process.pc == 1) {
        if (process.pid <= 2 && buffer_.size() == 3) {
            event = waitCondition(process, notFullQueue_, "notFull");
        } else if (process.pid > 2 && buffer_.empty()) {
            event = waitCondition(process, notEmptyQueue_, "notEmpty");
        } else {
            ++process.pc;
            event = "condition satisfied";
        }
    } else if (process.pc == 2) {
        if (process.pid <= 2) {
            buffer_.push_back(nextItem_++);
            event = "insert(item)";
        } else {
            buffer_.pop_front();
            event = "remove(item)";
        }
        ++process.pc;
    } else if (process.pc == 3) {
        event = process.pid <= 2
            ? signalCondition(notEmptyQueue_, "notEmpty")
            : signalCondition(notFullQueue_, "notFull");
        ++process.pc;
    } else {
        leaveMonitor(process);
        process.pc = 0;
        event = "exit monitor";
    }

    if (process.state == PState::Running) {
        process.state = PState::Ready;
    }
    if (buffer_.size() > 3) {
        violation_ = true;
        statusMessage_ = "BUFFER OVERFLOW inside monitor.";
    } else if (violation_) {
        statusMessage_ = "Monitor invariant violated.";
    } else {
        statusMessage_ = ownerPid_ == 0 ? "Monitor is free."
                                       : "Monitor held by P" +
                                             std::to_string(ownerPid_);
    }
    refresh();
    return process.name + ": " + event;
}

const SyncProcess& MonitorEngine::proc(int pid) const { return findProcess(pid); }
const std::vector<SyncVariable>& MonitorEngine::variables() const {
    return variables_;
}
const std::vector<SyncQueue>& MonitorEngine::queues() const { return queues_; }
bool MonitorEngine::violation() const { return violation_; }
std::string MonitorEngine::statusMessage() const { return statusMessage_; }
int MonitorEngine::ownerPid() const { return ownerPid_; }
const std::deque<int>& MonitorEngine::buffer() const { return buffer_; }
const std::vector<int>& MonitorEngine::entryQueue() const { return entryQueue_; }
const std::vector<int>& MonitorEngine::notFullQueue() const {
    return notFullQueue_;
}
const std::vector<int>& MonitorEngine::notEmptyQueue() const {
    return notEmptyQueue_;
}

SyncProcess& MonitorEngine::findProcess(int pid) {
    for (SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

const SyncProcess& MonitorEngine::findProcess(int pid) const {
    for (const SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

std::string MonitorEngine::enter(SyncProcess& process) {
    if (ownerPid_ != 0) {
        if (std::find(entryQueue_.begin(), entryQueue_.end(), process.pid) ==
            entryQueue_.end()) {
            entryQueue_.push_back(process.pid);
        }
        process.state = PState::Waiting;
        return "enter monitor -> waiting in entry queue";
    }
    ownerPid_ = process.pid;
    process.insideMonitor = true;
    ++process.pc;
    return "enter monitor -> entered";
}

std::string MonitorEngine::waitCondition(
    SyncProcess& process, std::vector<int>& conditionQueue,
    const std::string& condition) {
    conditionQueue.push_back(process.pid);
    process.insideMonitor = false;
    process.state = PState::Waiting;
    ownerPid_ = 0;
    grantNextEntry();
    return "wait(" + condition + ") -> condition queue";
}

std::string MonitorEngine::signalCondition(
    std::vector<int>& conditionQueue, const std::string& condition) {
    if (conditionQueue.empty()) {
        return "signal(" + condition + ") -> no waiter";
    }
    const int pid = conditionQueue.front();
    conditionQueue.erase(conditionQueue.begin());
    entryQueue_.push_back(pid);
    return "signal(" + condition + ") -> P" + std::to_string(pid) +
           " moved to entry queue";
}

void MonitorEngine::leaveMonitor(SyncProcess& process) {
    process.insideMonitor = false;
    ownerPid_ = 0;
    grantNextEntry();
}

void MonitorEngine::grantNextEntry() {
    if (ownerPid_ != 0 || entryQueue_.empty()) return;
    const int pid = entryQueue_.front();
    entryQueue_.erase(entryQueue_.begin());
    SyncProcess& process = findProcess(pid);
    ownerPid_ = pid;
    process.insideMonitor = true;
    process.state = PState::Ready;
    if (process.pc == 0) ++process.pc;
}

void MonitorEngine::refresh() {
    variables_ = {
        {"monitor owner", ownerPid_ == 0 ? "none" : "P" + std::to_string(ownerPid_), false},
        {"buffer count", std::to_string(buffer_.size()), false},
        {"next item", std::to_string(nextItem_), false}
    };
    queues_ = {
        {"entry", entryQueue_},
        {"notFull", notFullQueue_},
        {"notEmpty", notEmptyQueue_}
    };
}

} // namespace syncsim
