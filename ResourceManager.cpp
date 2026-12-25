#include "ResourceManager.h"
#include <algorithm>

ResourceManager::Record* ResourceManager::find(int pid) {
    auto it = std::find_if(processes_.begin(), processes_.end(), [pid](const Record& item) { return item.pid == pid; });
    return it == processes_.end() ? nullptr : &*it;
}

const ResourceManager::Record* ResourceManager::find(int pid) const {
    auto it = std::find_if(processes_.begin(), processes_.end(), [pid](const Record& item) { return item.pid == pid; });
    return it == processes_.end() ? nullptr : &*it;
}

void ResourceManager::syncProcesses(const std::vector<Process>& list) {
    for (const auto& process : list) {
        if (!find(process.id)) processes_.push_back({process.id, PState::Ready, std::vector<int>(resources_.size()), -1, 0});
    }
}

bool ResourceManager::addResource(const std::string& name, int total, std::string& err) {
    if (name.empty() || total < 1) {
        err = name.empty() ? "Resource name is empty or already exists." : "Instances must be at least 1.";
        return false;
    }
    if (std::any_of(resources_.begin(), resources_.end(), [&name](const Resource& item) { return item.name == name; })) {
        err = "Resource name is empty or already exists.";
        return false;
    }
    resources_.push_back({name, total, total});
    for (auto& process : processes_) process.held.push_back(0);
    return true;
}

ResourceManager::Outcome ResourceManager::request(int pid, int resIdx, int count, std::string& err) {
    Record* process = find(pid);
    if (!process || resIdx < 0 || resIdx >= static_cast<int>(resources_.size()) || count < 1) {
        err = count < 1 ? "Count must be at least 1." : "Select a process and a resource first.";
        return Outcome::Error;
    }
    if (process->state == PState::Waiting || process->state == PState::Terminated) {
        err = "This process cannot make a request right now.";
        return Outcome::Error;
    }
    if (count > resources_[resIdx].total) {
        err = "Request exceeds total instances of this resource.";
        return Outcome::Error;
    }
    if (count <= resources_[resIdx].available) {
        resources_[resIdx].available -= count;
        process->held[resIdx] += count;
        return Outcome::Granted;
    }
    process->pendingResource = resIdx;
    process->pending = count;
    process->state = PState::Waiting;
    waitingOrder_.push_back(pid);
    return Outcome::Waiting;
}

bool ResourceManager::release(int pid, int resIdx, int count, std::string& err) {
    Record* process = find(pid);
    if (!process || resIdx < 0 || resIdx >= static_cast<int>(resources_.size())) {
        err = "Select a process and a resource first.";
        return false;
    }
    if (count < 1) { err = "Count must be at least 1."; return false; }
    if (count > process->held[resIdx]) { err = "Process does not hold that many instances."; return false; }
    process->held[resIdx] -= count;
    resources_[resIdx].available += count;
    grantPending();
    return true;
}

void ResourceManager::terminate(int pid) {
    Record* process = find(pid);
    if (!process || process->state == PState::Terminated) return;
    for (int i = 0; i < static_cast<int>(resources_.size()); ++i) {
        resources_[i].available += process->held[i];
        process->held[i] = 0;
    }
    process->pendingResource = -1;
    process->pending = 0;
    process->state = PState::Terminated;
    grantPending();
}

void ResourceManager::grantPending() {
    bool granted;
    do {
        granted = false;
        for (auto it = waitingOrder_.begin(); it != waitingOrder_.end();) {
            Record* process = find(*it);
            if (!process || process->state != PState::Waiting) { it = waitingOrder_.erase(it); continue; }
            if (process->pending <= resources_[process->pendingResource].available) {
                resources_[process->pendingResource].available -= process->pending;
                process->held[process->pendingResource] += process->pending;
                process->pending = 0;
                process->pendingResource = -1;
                process->state = PState::Ready;
                it = waitingOrder_.erase(it);
                granted = true;
            } else ++it;
        }
    } while (granted);
}

const std::vector<Resource>& ResourceManager::resources() const { return resources_; }
int ResourceManager::allocation(int pid, int resIdx) const { const Record* p = find(pid); return p && resIdx >= 0 && resIdx < static_cast<int>(p->held.size()) ? p->held[resIdx] : 0; }
int ResourceManager::pendingCount(int pid) const { const Record* p = find(pid); return p ? p->pending : 0; }
int ResourceManager::pendingRes(int pid) const { const Record* p = find(pid); return p ? p->pendingResource : -1; }
PState ResourceManager::state(int pid) const { const Record* p = find(pid); return p ? p->state : PState::Ready; }
std::vector<int> ResourceManager::processIds() const { std::vector<int> ids; for (const auto& p : processes_) ids.push_back(p.pid); return ids; }
void ResourceManager::reset() { resources_.clear(); processes_.clear(); waitingOrder_.clear(); }
