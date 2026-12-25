#pragma once

#include "Types.h"
#include <vector>

ScheduleResult runSchedule(const std::vector<Process>& list, Algorithm algo, int quantum);
