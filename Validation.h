#pragma once

#include "Types.h"
#include <string>
#include <vector>

namespace Validation {
    bool process(const std::vector<Process>& list, int id, int arrival, int burst, std::string& err);
    bool canRun(const std::vector<Process>& list, std::string& err);
    bool quantum(int value, std::string& err);
    bool resource(const std::string& name, int total, const std::vector<std::string>& existing, std::string& err);
    bool count(int value, std::string& err);
}
