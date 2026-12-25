#include "ProducerConsumer.h"

#include <stdexcept>

namespace syncsim {

ProducerConsumerEngine::ProducerConsumerEngine(BufferMode mode) : mode_(mode) {
    reset();
}

void ProducerConsumerEngine::reset() {
    buffer_.clear();
    consumedItems_.clear();
    nextItem_ = 1;
    empty_ = SyncSemaphore(3);
    full_ = SyncSemaphore(0);
    mutex_ = SyncSemaphore(1);
    overflow_ = false;
    underflow_ = false;
    violation_ = false;
    statusMessage_ = "Buffer operations are synchronized.";
    processes_.clear();
    for (int pid = 1; pid <= 4; ++pid) {
        SyncProcess process;
        process.pid = pid;
        process.name = "P" + std::to_string(pid);
        if (pid <= 2) {
            process.code = mode_ == BufferMode::Synchronized
                ? std::vector<std::string>{
                      "wait(empty)", "wait(mutex)", "insert(item)",
                      "signal(mutex)", "signal(full)"}
                : std::vector<std::string>{"insert(item)"};
        } else {
            process.code = mode_ == BufferMode::Synchronized
                ? std::vector<std::string>{
                      "wait(full)", "wait(mutex)", "remove(item)",
                      "signal(mutex)", "signal(empty)"}
                : std::vector<std::string>{"remove(item)"};
        }
        process.criticalLines = mode_ == BufferMode::Synchronized
                                    ? std::vector<int>{2}
                                    : std::vector<int>{0};
        processes_.push_back(process);
    }
    refresh();
}

void ProducerConsumerEngine::reset(BufferMode mode) {
    mode_ = mode;
    reset();
}

int ProducerConsumerEngine::processCount() const { return 4; }

bool ProducerConsumerEngine::isRunnable(int pid) const {
    const SyncProcess& process = findProcess(pid);
    return process.state == PState::Ready || process.state == PState::Running;
}

std::string ProducerConsumerEngine::step(int pid) {
    SyncProcess& process = findProcess(pid);
    if (!isRunnable(pid)) {
        throw std::invalid_argument("The selected process is not runnable.");
    }
    process.state = PState::Running;
    std::string event;

    if (mode_ == BufferMode::Unsafe) {
        bufferOperation(process);
        process.state = PState::Ready;
        refresh();
        return process.name + ": " + process.code[0];
    }

    if (process.pid <= 2) {
        if (process.pc == 0) {
            if (!empty_.wait(process)) {
                refresh();
                return process.name + ": wait(empty) -> BLOCKED";
            }
            ++process.pc;
            event = "wait(empty) -> granted";
        } else if (process.pc == 1) {
            if (!mutex_.wait(process)) {
                queues_.clear();
                refresh();
                return process.name + ": wait(mutex) -> BLOCKED";
            }
            process.insideCritical = true;
            ++process.pc;
            event = "wait(mutex) -> granted";
        } else if (process.pc == 2) {
            bufferOperation(process);
            ++process.pc;
            event = "insert(item)";
        } else if (process.pc == 3) {
            signalMutex(process);
            ++process.pc;
            event = "signal(mutex)";
        } else {
            full_.signal(processes_);
            process.pc = 0;
            event = "signal(full)";
        }
    } else if (process.pc == 0) {
        if (!full_.wait(process)) {
            refresh();
            return process.name + ": wait(full) -> BLOCKED";
        }
        ++process.pc;
        event = "wait(full) -> granted";
    } else if (process.pc == 1) {
        if (!mutex_.wait(process)) {
            refresh();
            return process.name + ": wait(mutex) -> BLOCKED";
        }
        process.insideCritical = true;
        ++process.pc;
        event = "wait(mutex) -> granted";
    } else if (process.pc == 2) {
        bufferOperation(process);
        ++process.pc;
        event = "remove(item)";
    } else if (process.pc == 3) {
        signalMutex(process);
        ++process.pc;
        event = "signal(mutex)";
    } else {
        empty_.signal(processes_);
        process.pc = 0;
        event = "signal(empty)";
    }

    if (process.state == PState::Running) {
        process.state = PState::Ready;
    }
    refresh();
    return process.name + ": " + event;
}

const SyncProcess& ProducerConsumerEngine::proc(int pid) const {
    return findProcess(pid);
}
const std::vector<SyncVariable>& ProducerConsumerEngine::variables() const {
    return variables_;
}
const std::vector<SyncQueue>& ProducerConsumerEngine::queues() const {
    return queues_;
}
bool ProducerConsumerEngine::violation() const { return violation_; }
std::string ProducerConsumerEngine::statusMessage() const {
    return statusMessage_;
}
int ProducerConsumerEngine::bufferCount() const {
    return static_cast<int>(buffer_.size());
}
const std::deque<int>& ProducerConsumerEngine::buffer() const { return buffer_; }
const std::vector<int>& ProducerConsumerEngine::consumedItems() const {
    return consumedItems_;
}
bool ProducerConsumerEngine::overflow() const { return overflow_; }
bool ProducerConsumerEngine::underflow() const { return underflow_; }
BufferMode ProducerConsumerEngine::mode() const { return mode_; }

SyncProcess& ProducerConsumerEngine::findProcess(int pid) {
    for (SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

const SyncProcess& ProducerConsumerEngine::findProcess(int pid) const {
    for (const SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

void ProducerConsumerEngine::refresh() {
    variables_ = {
        {"empty", std::to_string(empty_.value()), false},
        {"full", std::to_string(full_.value()), false},
        {"mutex", std::to_string(mutex_.value()), false},
        {"buffer count", std::to_string(buffer_.size()), false},
        {"next item", std::to_string(nextItem_), false}
    };
    queues_ = {
        {"empty", empty_.waiting()},
        {"full", full_.waiting()},
        {"mutex", mutex_.waiting()}
    };
}

void ProducerConsumerEngine::setFailure(const std::string& message) {
    violation_ = true;
    statusMessage_ = message;
}

int ProducerConsumerEngine::bufferOperation(SyncProcess& process) {
    if (process.pid <= 2) {
        if (buffer_.size() == 3) {
            overflow_ = true;
            setFailure("BUFFER OVERFLOW");
            return 0;
        }
        buffer_.push_back(nextItem_++);
        return buffer_.back();
    }
    if (buffer_.empty()) {
        underflow_ = true;
        setFailure("BUFFER UNDERFLOW");
        return 0;
    }
    const int item = buffer_.front();
    buffer_.pop_front();
    consumedItems_.push_back(item);
    return item;
}

void ProducerConsumerEngine::signalMutex(SyncProcess& process) {
    process.insideCritical = false;
    const int nextOwner = mutex_.signal(processes_);
    if (nextOwner != 0) {
        findProcess(nextOwner).insideCritical = true;
    }
}

} // namespace syncsim
