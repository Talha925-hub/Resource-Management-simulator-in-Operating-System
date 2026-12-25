#include "DeadlockDetector.h"
#include <algorithm>

DeadlockResult DeadlockDetector::detect(const ResourceManager& manager) {
    const auto ids = manager.processIds();
    std::vector<int> work;
    for (const auto& resource : manager.resources()) work.push_back(resource.available);
    std::vector<bool> finish;
    for (int pid : ids) {
        bool holdsNothing = true;
        for (int r = 0; r < static_cast<int>(work.size()); ++r) holdsNothing = holdsNothing && manager.allocation(pid, r) == 0;
        finish.push_back(holdsNothing);
    }
    bool found;
    do {
        found = false;
        for (int i = 0; i < static_cast<int>(ids.size()); ++i) {
            if (finish[i]) continue;
            bool canFinish = true;
            for (int r = 0; r < static_cast<int>(work.size()); ++r) {
                int request = manager.pendingRes(ids[i]) == r ? manager.pendingCount(ids[i]) : 0;
                if (request > work[r]) canFinish = false;
            }
            if (canFinish) {
                for (int r = 0; r < static_cast<int>(work.size()); ++r) work[r] += manager.allocation(ids[i], r);
                finish[i] = true;
                found = true;
            }
        }
    } while (found);
    DeadlockResult result{false, {}};
    for (int i = 0; i < static_cast<int>(ids.size()); ++i) if (!finish[i]) result.pids.push_back(ids[i]);
    result.deadlock = !result.pids.empty();
    return result;
}
