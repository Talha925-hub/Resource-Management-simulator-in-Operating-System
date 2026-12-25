#include "Validation.h"
#include <algorithm>

namespace Validation {
    bool process(const std::vector<Process>& list, int id, int arrival, int burst, std::string& err) {
        if (id < 1 || std::any_of(list.begin(), list.end(), [id](const Process& p) { return p.id == id; })) {
            err = "Process ID must be a positive number not used before.";
            return false;
        }
        if (arrival < 0) {
            err = "Arrival time cannot be negative.";
            return false;
        }
        if (burst < 1) {
            err = "Burst time must be at least 1.";
            return false;
        }
        if (list.size() >= 100) {
            err = "Maximum 100 processes allowed.";
            return false;
        }
        return true;
    }

    bool canRun(const std::vector<Process>& list, std::string& err) {
        if (list.empty()) {
            err = "Add at least one process first.";
            return false;
        }
        return true;
    }

    bool quantum(int value, std::string& err) {
        if (value < 1) {
            err = "Time quantum must be at least 1.";
            return false;
        }
        return true;
    }

    bool resource(const std::string& name, int total, const std::vector<std::string>& existing, std::string& err) {
        if (name.empty() || std::find(existing.begin(), existing.end(), name) != existing.end()) {
            err = "Resource name is empty or already exists.";
            return false;
        }
        if (total < 1) {
            err = "Instances must be at least 1.";
            return false;
        }
        return true;
    }

    bool count(int value, std::string& err) {
        if (value < 1) {
            err = "Count must be at least 1.";
            return false;
        }
        return true;
    }
}
