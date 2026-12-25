#pragma once

#include "SyncEngine.h"
#include "SyncSemaphore.h"

#include <deque>
#include <vector>

namespace syncsim {

enum class BufferMode { Synchronized, Unsafe };

class ProducerConsumerEngine final : public SyncEngine {
public:
    explicit ProducerConsumerEngine(
        BufferMode mode = BufferMode::Synchronized);

    void reset() override;
    void reset(BufferMode mode);
    int processCount() const override;
    bool isRunnable(int pid) const override;
    std::string step(int pid) override;
    const SyncProcess& proc(int pid) const override;
    const std::vector<SyncVariable>& variables() const override;
    const std::vector<SyncQueue>& queues() const override;
    bool violation() const override;
    std::string statusMessage() const override;

    int bufferCount() const;
    const std::deque<int>& buffer() const;
    const std::vector<int>& consumedItems() const;
    bool overflow() const;
    bool underflow() const;
    BufferMode mode() const;

private:
    BufferMode mode_;
    std::vector<SyncProcess> processes_;
    std::deque<int> buffer_;
    std::vector<int> consumedItems_;
    int nextItem_ = 1;
    SyncSemaphore empty_{3};
    SyncSemaphore full_{0};
    SyncSemaphore mutex_{1};
    std::vector<SyncVariable> variables_;
    std::vector<SyncQueue> queues_;
    bool overflow_ = false;
    bool underflow_ = false;
    bool violation_ = false;
    std::string statusMessage_;

    SyncProcess& findProcess(int pid);
    const SyncProcess& findProcess(int pid) const;
    void refresh();
    void setFailure(const std::string& message);
    int bufferOperation(SyncProcess& process);
    void signalMutex(SyncProcess& process);
};

} // namespace syncsim
