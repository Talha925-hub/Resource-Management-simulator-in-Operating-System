#pragma once

#include <string>
#include <vector>

enum class Algorithm { FCFS, SJF, RR };
enum class PState { Ready, Running, Waiting, Terminated };

struct Process {
    int id;
    int arrival;
    int burst;
};

struct GanttSlice {
    int pid;
    int start;
    int end;
};

struct ProcessResult {
    int id;
    int arrival;
    int burst;
    int completion;
    int turnaround;
    int waiting;
};

struct ScheduleResult {
    std::vector<GanttSlice> gantt;
    std::vector<ProcessResult> rows;
    double avgWaiting = 0.0;
    double avgTurnaround = 0.0;
};

struct DeadlockResult {
    bool deadlock;
    std::vector<int> pids;
};
