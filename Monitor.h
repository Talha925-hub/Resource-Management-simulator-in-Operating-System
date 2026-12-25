#pragma once

#include "SyncEngine.h"

#include <deque>
#include <vector>

namespace syncsim {

class MonitorEngine final : public SyncEngine {
public:
    MonitorEngine();

    void reset() override;
    int processCount() const override;
    bool isRunnable(int pid) const override;
    std::string step(int pid) override;
    const SyncProcess& proc(int pid) const override;
    const std::vector<SyncVariable>& variables() const override;
    const std::vector<SyncQueue>& queues() const override;
    bool violation() const override;
    std::string statusMessage() const override;

    int ownerPid() const;
    const std::deque<int>& buffer() const;
    const std::vector<int>& entryQueue() const;
    const std::vector<int>& notFullQueue() const;
    const std::vector<int>& notEmptyQueue() const;

private:
    std::vector<SyncProcess> processes_;
    std::deque<int> buffer_;
    std::vector<int> entryQueue_;
    std::vector<int> notFullQueue_;
    std::vector<int> notEmptyQueue_;
    std::vector<SyncVariable> variables_;
    std::vector<SyncQueue> queues_;
    int ownerPid_ = 0;
    int nextItem_ = 1;
    bool violation_ = false;
    std::string statusMessage_;

    SyncProcess& findProcess(int pid);
    const SyncProcess& findProcess(int pid) const;
    std::string enter(SyncProcess& process);
    std::string waitCondition(SyncProcess& process,
                              std::vector<int>& conditionQueue,
                              const std::string& condition);
    std::string signalCondition(std::vector<int>& conditionQueue,
                                const std::string& condition);
    void leaveMonitor(SyncProcess& process);
    void grantNextEntry();
    void refresh();
};

} // namespace syncsim
