#pragma once

#include "SyncEngine.h"
#include "SyncSemaphore.h"

#include <array>

namespace syncsim {

enum class DiningMode { Naive, Fixed };
enum class PhilosopherState { Thinking, Hungry, Eating };

class DiningPhilosophersEngine final : public SyncEngine {
public:
    explicit DiningPhilosophersEngine(DiningMode mode = DiningMode::Naive);

    void reset() override;
    void reset(DiningMode mode);
    int processCount() const override;
    bool isRunnable(int pid) const override;
    std::string step(int pid) override;
    const SyncProcess& proc(int pid) const override;
    const std::vector<SyncVariable>& variables() const override;
    const std::vector<SyncQueue>& queues() const override;
    bool violation() const override;
    std::string statusMessage() const override;

    DiningMode mode() const;
    PhilosopherState philosopherState(int pid) const;
    const std::array<int, 5>& chopstickOwners() const;
    int waitingChopstick(int pid) const;
    unsigned int timesEaten(int pid) const;
    bool deadlocked() const;

private:
    DiningMode mode_;
    std::vector<SyncProcess> processes_;
    std::array<SyncSemaphore, 5> chopsticks_{
        SyncSemaphore(1), SyncSemaphore(1), SyncSemaphore(1),
        SyncSemaphore(1), SyncSemaphore(1)};
    SyncSemaphore room_{4};
    std::array<int, 5> owners_{{-1, -1, -1, -1, -1}};
    std::array<int, 5> waitingFor_{{-1, -1, -1, -1, -1}};
    std::array<bool, 5> atTable_{{false, false, false, false, false}};
    std::array<PhilosopherState, 5> states_{{
        PhilosopherState::Thinking, PhilosopherState::Thinking,
        PhilosopherState::Thinking, PhilosopherState::Thinking,
        PhilosopherState::Thinking}};
    std::array<unsigned int, 5> meals_{{0, 0, 0, 0, 0}};
    std::vector<SyncVariable> variables_;
    std::vector<SyncQueue> queues_;
    bool violation_ = false;
    std::string statusMessage_;

    SyncProcess& findProcess(int pid);
    const SyncProcess& findProcess(int pid) const;
    void refresh();
    int left(int pid) const;
    int right(int pid) const;
    std::string stepNaive(SyncProcess& process, int slot);
    std::string stepFixed(SyncProcess& process, int slot);
    void releaseFork(int pid, int fork);
    void signalRoom();
    void updateDeadlock();
};

} // namespace syncsim
