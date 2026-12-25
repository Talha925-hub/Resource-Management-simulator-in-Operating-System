#pragma once

#include "Types.h"
#include <string>
#include <vector>

struct Resource {
    std::string name;
    int total;
    int available;
};

class ResourceManager {
public:
    enum class Outcome { Granted, Waiting, Error };

    void syncProcesses(const std::vector<Process>& list);
    bool addResource(const std::string& name, int total, std::string& err);
    Outcome request(int pid, int resIdx, int count, std::string& err);
    bool release(int pid, int resIdx, int count, std::string& err);
    void terminate(int pid);
    const std::vector<Resource>& resources() const;
    int allocation(int pid, int resIdx) const;
    int pendingCount(int pid) const;
    int pendingRes(int pid) const;
    PState state(int pid) const;
    std::vector<int> processIds() const;
    void reset();

private:
    struct Record { int pid; PState state = PState::Ready; std::vector<int> held; int pendingResource = -1; int pending = 0; };
    std::vector<Resource> resources_;
    std::vector<Record> processes_;
    std::vector<int> waitingOrder_;
    Record* find(int pid);
    const Record* find(int pid) const;
    void grantPending();
};
