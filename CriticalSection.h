#pragma once

#include "SyncEngine.h"

namespace syncsim {

class CriticalSectionEngine final : public SyncEngine {
public:
    explicit CriticalSectionEngine(CriticalMode mode = CriticalMode::None,
                                   int semaphoreInitial = 1,
                                   int processCount = 2);

    void reset() override;
    void reset(CriticalMode mode, int semaphoreInitial = 1,
               int processCount = 2);
    int processCount() const override;
    bool isRunnable(int pid) const override;
    std::string step(int pid) override;
    const SyncProcess& proc(int pid) const override;
    const std::vector<SyncVariable>& variables() const override;
    const std::vector<SyncQueue>& queues() const override;
    bool violation() const override;
    std::string statusMessage() const override;

    CriticalMode mode() const;
    int counter() const;
    int semaphoreValue() const;

private:
    CriticalMode mode_;
    int initialSemaphore_;
    int processCount_;
    int counter_ = 0;
    int lock_ = 0;
    int turn_ = 0;
    std::vector<bool> flags_;
    std::vector<SyncProcess> processes_;
    std::vector<int> semaphoreQueue_;
    std::vector<SyncVariable> variables_;
    std::vector<SyncQueue> queues_;
    bool violation_ = false;
    std::string statusMessage_;

    SyncProcess& findProcess(int pid);
    const SyncProcess& findProcess(int pid) const;
    void refreshVariables();
    void checkViolation();
    int countSemaphoreOwners() const;
    void finishStep(SyncProcess& process);
    std::string runNone(SyncProcess& process);
    std::string runPeterson(SyncProcess& process);
    std::string runHardwareLock(SyncProcess& process);
    std::string runSemaphore(SyncProcess& process);
    std::string runCriticalLine(SyncProcess& process, int unlockPc);
};

} // namespace syncsim
