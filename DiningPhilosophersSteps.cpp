#include "DiningPhilosophers.h"

namespace syncsim {

std::string DiningPhilosophersEngine::stepNaive(SyncProcess& process,
                                                int slot) {
    if (process.pc == 0) {
        const int fork = left(process.pid);
        if (!chopsticks_[static_cast<std::size_t>(fork)].wait(process)) {
            waitingFor_[static_cast<std::size_t>(slot)] = fork;
            states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
            return "wait(left chopstick) -> BLOCKED";
        }
        owners_[static_cast<std::size_t>(fork)] = process.pid;
        waitingFor_[static_cast<std::size_t>(slot)] = -1;
        states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
        ++process.pc;
        return "picked up left chopstick";
    }
    if (process.pc == 1) {
        const int fork = right(process.pid);
        if (!chopsticks_[static_cast<std::size_t>(fork)].wait(process)) {
            waitingFor_[static_cast<std::size_t>(slot)] = fork;
            states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
            return "wait(right chopstick) -> BLOCKED";
        }
        owners_[static_cast<std::size_t>(fork)] = process.pid;
        waitingFor_[static_cast<std::size_t>(slot)] = -1;
        ++process.pc;
        return "picked up right chopstick";
    }
    if (process.pc == 2) {
        states_[static_cast<std::size_t>(slot)] = PhilosopherState::Eating;
        ++meals_[static_cast<std::size_t>(slot)];
        ++process.pc;
        return "eat";
    }
    if (process.pc == 3) {
        states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
        ++process.pc;
        return "finish eating";
    }
    if (process.pc == 4) {
        releaseFork(process.pid, right(process.pid));
        ++process.pc;
        return "signal(right chopstick)";
    }
    if (process.pc == 5) {
        releaseFork(process.pid, left(process.pid));
        ++process.pc;
        return "signal(left chopstick)";
    }
    states_[static_cast<std::size_t>(slot)] = PhilosopherState::Thinking;
    process.pc = 0;
    return "think";
}

std::string DiningPhilosophersEngine::stepFixed(SyncProcess& process,
                                                int slot) {
    if (process.pc == 0) {
        if (!room_.wait(process)) {
            states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
            return "wait(room) -> BLOCKED";
        }
        atTable_[static_cast<std::size_t>(slot)] = true;
        states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
        ++process.pc;
        return "wait(room) -> granted";
    }
    if (process.pc == 1 || process.pc == 2) {
        const int fork = process.pc == 1 ? left(process.pid) : right(process.pid);
        if (!chopsticks_[static_cast<std::size_t>(fork)].wait(process)) {
            waitingFor_[static_cast<std::size_t>(slot)] = fork;
            states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
            return process.pc == 1
                ? "wait(left chopstick) -> BLOCKED"
                : "wait(right chopstick) -> BLOCKED";
        }
        owners_[static_cast<std::size_t>(fork)] = process.pid;
        waitingFor_[static_cast<std::size_t>(slot)] = -1;
        ++process.pc;
        return process.pc == 2
            ? "picked up left chopstick"
            : "picked up right chopstick";
    }
    if (process.pc == 3) {
        states_[static_cast<std::size_t>(slot)] = PhilosopherState::Eating;
        ++meals_[static_cast<std::size_t>(slot)];
        ++process.pc;
        return "eat";
    }
    if (process.pc == 4) {
        states_[static_cast<std::size_t>(slot)] = PhilosopherState::Hungry;
        ++process.pc;
        return "finish eating";
    }
    if (process.pc == 5) {
        releaseFork(process.pid, right(process.pid));
        ++process.pc;
        return "signal(right chopstick)";
    }
    if (process.pc == 6) {
        releaseFork(process.pid, left(process.pid));
        ++process.pc;
        return "signal(left chopstick)";
    }
    signalRoom();
    atTable_[static_cast<std::size_t>(slot)] = false;
    states_[static_cast<std::size_t>(slot)] = PhilosopherState::Thinking;
    process.pc = 0;
    return "signal(room); think";
}

void DiningPhilosophersEngine::releaseFork(int pid, int fork) {
    if (owners_[static_cast<std::size_t>(fork)] != pid) return;
    const int wake = chopsticks_[static_cast<std::size_t>(fork)].signal(processes_);
    owners_[static_cast<std::size_t>(fork)] = wake == 0 ? -1 : wake;
    if (wake != 0) {
        waitingFor_[static_cast<std::size_t>(wake - 1)] = -1;
        states_[static_cast<std::size_t>(wake - 1)] = PhilosopherState::Hungry;
    }
}

void DiningPhilosophersEngine::signalRoom() {
    const int wake = room_.signal(processes_);
    if (wake != 0) {
        atTable_[static_cast<std::size_t>(wake - 1)] = true;
        states_[static_cast<std::size_t>(wake - 1)] = PhilosopherState::Hungry;
    }
}

void DiningPhilosophersEngine::updateDeadlock() {
    bool allWaiting = true;
    bool allLeftHeld = true;
    for (int pid = 1; pid <= 5; ++pid) {
        allWaiting = allWaiting && findProcess(pid).state == PState::Waiting;
        allLeftHeld = allLeftHeld &&
            owners_[static_cast<std::size_t>(left(pid))] == pid;
    }
    if (mode_ == DiningMode::Naive && allWaiting && allLeftHeld) {
        violation_ = true;
        statusMessage_ = "DEADLOCK: all philosophers are waiting";
    } else if (!violation_) {
        statusMessage_ = "No dining-philosophers deadlock.";
    }
}

} // namespace syncsim
