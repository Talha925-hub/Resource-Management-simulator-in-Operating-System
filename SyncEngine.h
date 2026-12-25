#pragma once

#include "SyncTypes.h"

#include <string>
#include <vector>

namespace syncsim {

class SyncEngine {
public:
    virtual ~SyncEngine() = default;

    virtual void reset() = 0;
    virtual int processCount() const = 0;
    virtual bool isRunnable(int pid) const = 0;
    virtual std::string step(int pid) = 0;
    virtual const SyncProcess& proc(int pid) const = 0;
    virtual const std::vector<SyncVariable>& variables() const = 0;
    virtual const std::vector<SyncQueue>& queues() const = 0;
    virtual bool violation() const = 0;
    virtual std::string statusMessage() const = 0;
};

} // namespace syncsim
