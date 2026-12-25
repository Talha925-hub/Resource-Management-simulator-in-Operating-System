#pragma once

#include "SyncEngine.h"
#include "SyncSemaphore.h"

#include <vector>

namespace syncsim {

class ReadersWritersEngine final : public SyncEngine {
public:
    ReadersWritersEngine();

    void reset() override;
    int processCount() const override;
    bool isRunnable(int pid) const override;
    std::string step(int pid) override;
    const SyncProcess& proc(int pid) const override;
    const std::vector<SyncVariable>& variables() const override;
    const std::vector<SyncQueue>& queues() const override;
    bool violation() const override;
    std::string statusMessage() const override;

    int readCount() const;
    int activeReaders() const;
    int writerInside() const;
    int maximumConcurrentReaders() const;

private:
    std::vector<SyncProcess> processes_;
    SyncSemaphore mutex_{1};
    SyncSemaphore wrt_{1};
    int readCount_ = 0;
    int writerInside_ = 0;
    int maximumConcurrentReaders_ = 0;
    std::vector<bool> readerActive_;
    std::vector<SyncVariable> variables_;
    std::vector<SyncQueue> queues_;
    bool violation_ = false;
    std::string statusMessage_;

    SyncProcess& findProcess(int pid);
    const SyncProcess& findProcess(int pid) const;
    void refresh();
    void signalMutex(SyncProcess& process);
    void signalWriter(SyncProcess& process);
    std::string stepReader(SyncProcess& process);
    std::string stepWriter(SyncProcess& process);
    void checkViolation();
};

} // namespace syncsim
