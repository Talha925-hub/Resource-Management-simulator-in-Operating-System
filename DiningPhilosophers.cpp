#include "DiningPhilosophers.h"

#include <stdexcept>

namespace syncsim {

DiningPhilosophersEngine::DiningPhilosophersEngine(DiningMode mode)
    : mode_(mode) {
    reset();
}

void DiningPhilosophersEngine::reset() {
    processes_.clear();
    chopsticks_ = {SyncSemaphore(1), SyncSemaphore(1), SyncSemaphore(1),
                   SyncSemaphore(1), SyncSemaphore(1)};
    room_ = SyncSemaphore(4);
    owners_.fill(-1);
    waitingFor_.fill(-1);
    atTable_.fill(false);
    states_.fill(PhilosopherState::Thinking);
    meals_.fill(0);
    violation_ = false;
    statusMessage_ = "Philosophers are thinking.";

    for (int pid = 1; pid <= 5; ++pid) {
        SyncProcess process;
        process.pid = pid;
        process.name = "P" + std::to_string(pid);
        process.code = mode_ == DiningMode::Naive
            ? std::vector<std::string>{
                  "wait(left chopstick)", "wait(right chopstick)", "eat",
                  "finish eating", "signal(right)", "signal(left)", "think"}
            : std::vector<std::string>{
                  "wait(room)", "wait(left chopstick)", "wait(right chopstick)",
                  "eat", "finish eating", "signal(right)", "signal(left)",
                  "signal(room); think"};
        process.criticalLines = mode_ == DiningMode::Naive
                                    ? std::vector<int>{2, 3}
                                    : std::vector<int>{3, 4};
        processes_.push_back(process);
    }
    refresh();
}

void DiningPhilosophersEngine::reset(DiningMode mode) {
    mode_ = mode;
    reset();
}

int DiningPhilosophersEngine::processCount() const { return 5; }

bool DiningPhilosophersEngine::isRunnable(int pid) const {
    const SyncProcess& process = findProcess(pid);
    return process.state == PState::Ready || process.state == PState::Running;
}

std::string DiningPhilosophersEngine::step(int pid) {
    SyncProcess& process = findProcess(pid);
    if (!isRunnable(pid)) {
        throw std::invalid_argument("The selected process is not runnable.");
    }
    process.state = PState::Running;
    const int slot = pid - 1;
    std::string event;

    if (mode_ == DiningMode::Fixed) {
        event = stepFixed(process, slot);
    } else {
        event = stepNaive(process, slot);
    }
    if (process.state == PState::Running) {
        process.state = PState::Ready;
    }
    updateDeadlock();
    refresh();
    return process.name + ": " + event;
}

const SyncProcess& DiningPhilosophersEngine::proc(int pid) const {
    return findProcess(pid);
}
const std::vector<SyncVariable>& DiningPhilosophersEngine::variables() const {
    return variables_;
}
const std::vector<SyncQueue>& DiningPhilosophersEngine::queues() const {
    return queues_;
}
bool DiningPhilosophersEngine::violation() const { return violation_; }
std::string DiningPhilosophersEngine::statusMessage() const {
    return statusMessage_;
}
DiningMode DiningPhilosophersEngine::mode() const { return mode_; }
PhilosopherState DiningPhilosophersEngine::philosopherState(int pid) const {
    if (pid < 1 || pid > 5) throw std::out_of_range("Unknown philosopher id.");
    return states_[static_cast<std::size_t>(pid - 1)];
}
const std::array<int, 5>& DiningPhilosophersEngine::chopstickOwners() const {
    return owners_;
}
int DiningPhilosophersEngine::waitingChopstick(int pid) const {
    if (pid < 1 || pid > 5) throw std::out_of_range("Unknown philosopher id.");
    return waitingFor_[static_cast<std::size_t>(pid - 1)];
}
unsigned int DiningPhilosophersEngine::timesEaten(int pid) const {
    if (pid < 1 || pid > 5) throw std::out_of_range("Unknown philosopher id.");
    return meals_[static_cast<std::size_t>(pid - 1)];
}
bool DiningPhilosophersEngine::deadlocked() const {
    return statusMessage_ == "DEADLOCK: all philosophers are waiting";
}

SyncProcess& DiningPhilosophersEngine::findProcess(int pid) {
    for (SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

const SyncProcess& DiningPhilosophersEngine::findProcess(int pid) const {
    for (const SyncProcess& process : processes_) {
        if (process.pid == pid) return process;
    }
    throw std::out_of_range("Unknown process id.");
}

int DiningPhilosophersEngine::left(int pid) const { return pid - 1; }
int DiningPhilosophersEngine::right(int pid) const { return pid % 5; }

void DiningPhilosophersEngine::refresh() {
    variables_.clear();
    for (int i = 0; i < 5; ++i) {
        variables_.push_back({
            "chopstick[" + std::to_string(i) + "]",
            owners_[static_cast<std::size_t>(i)] < 0
                ? "free"
                : "P" + std::to_string(owners_[static_cast<std::size_t>(i)]),
            false});
    }
    if (mode_ == DiningMode::Fixed) {
        variables_.push_back({"room permits", std::to_string(room_.value()), false});
    }
    queues_.clear();
    if (mode_ == DiningMode::Fixed) {
        queues_.push_back({"room", room_.waiting()});
    }
    for (int i = 0; i < 5; ++i) {
        queues_.push_back({"chopstick[" + std::to_string(i) + "]",
                           chopsticks_[static_cast<std::size_t>(i)].waiting()});
    }
}

} // namespace syncsim
