#pragma once

#include "SyncTypes.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace syncsim {

class SyncSemaphore {
public:
    explicit SyncSemaphore(int initial = 0) : value_(initial) {
        if (initial < 0) {
            throw std::invalid_argument("Semaphore value cannot be negative.");
        }
    }

    bool wait(SyncProcess& process) {
        if (value_ > 0) {
            --value_;
            return true;
        }
        if (std::find(waiting_.begin(), waiting_.end(), process.pid) ==
            waiting_.end()) {
            waiting_.push_back(process.pid);
        }
        process.state = PState::Waiting;
        return false;
    }

    int signal(std::vector<SyncProcess>& processes) {
        if (waiting_.empty()) {
            ++value_;
            return 0;
        }
        const int pid = waiting_.front();
        waiting_.erase(waiting_.begin());
        for (SyncProcess& process : processes) {
            if (process.pid == pid) {
                ++process.pc;
                process.state = PState::Ready;
                return pid;
            }
        }
        throw std::out_of_range("Semaphore queue contains an unknown process.");
    }

    int value() const { return value_; }
    const std::vector<int>& waiting() const { return waiting_; }

private:
    int value_ = 0;
    std::vector<int> waiting_;
};

} // namespace syncsim
