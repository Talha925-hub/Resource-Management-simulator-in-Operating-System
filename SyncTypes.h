#pragma once

#include "core/Types.h"

#include <string>
#include <vector>

namespace syncsim {

enum class CriticalMode {
    None,
    Peterson,
    TestAndSet,
    CompareAndSwap,
    SemaphoreMutex
};

struct SyncProcess {
    int pid = 0;
    std::string name;
    int pc = 0;
    PState state = PState::Ready;
    std::vector<std::string> code;
    std::vector<int> criticalLines;
    unsigned int spinSteps = 0;
    unsigned int criticalEntries = 0;
    int registerValue = -1;
    bool insideCritical = false;
    bool insideMonitor = false;
};

struct SyncVariable {
    std::string name;
    std::string value;
    bool changed = false;
};

struct SyncQueue {
    std::string name;
    std::vector<int> pids;
};

} // namespace syncsim
