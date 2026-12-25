#include "Scheduler.h"
#include <algorithm>
#include <deque>
#include <numeric>

namespace {
    struct WorkProcess {
        Process process;
        int remaining;
        int completion = 0;
        bool done = false;
    };

    void addSlice(std::vector<GanttSlice>& gantt, int pid, int start, int end) {
        if (start == end) return;
        if (!gantt.empty() && gantt.back().pid == pid && gantt.back().end == start) {
            gantt.back().end = end;
        } else {
            gantt.push_back({pid, start, end});
        }
    }

    ScheduleResult finish(const std::vector<WorkProcess>& work, std::vector<GanttSlice> gantt) {
        ScheduleResult result;
        result.gantt = std::move(gantt);
        for (const auto& item : work) {
            int turnaround = item.completion - item.process.arrival;
            int waiting = turnaround - item.process.burst;
            result.rows.push_back({item.process.id, item.process.arrival, item.process.burst,
                                   item.completion, turnaround, waiting});
            result.avgWaiting += waiting;
            result.avgTurnaround += turnaround;
        }
        if (!work.empty()) {
            result.avgWaiting /= work.size();
            result.avgTurnaround /= work.size();
        }
        return result;
    }
}

ScheduleResult runSchedule(const std::vector<Process>& list, Algorithm algo, int quantum) {
    std::vector<WorkProcess> work;
    for (const auto& process : list) work.push_back({process, process.burst});
    std::vector<GanttSlice> gantt;
    if (work.empty()) return finish(work, std::move(gantt));

    if (algo == Algorithm::FCFS) {
        std::sort(work.begin(), work.end(), [](const WorkProcess& a, const WorkProcess& b) {
            return a.process.arrival != b.process.arrival ? a.process.arrival < b.process.arrival : a.process.id < b.process.id;
        });
        int time = 0;
        for (auto& item : work) {
            if (time < item.process.arrival) { addSlice(gantt, -1, time, item.process.arrival); time = item.process.arrival; }
            addSlice(gantt, item.process.id, time, time + item.process.burst);
            time += item.process.burst;
            item.completion = time;
        }
    } else if (algo == Algorithm::SJF) {
        int time = 0;
        int done = 0;
        while (done < static_cast<int>(work.size())) {
            int chosen = -1;
            for (int i = 0; i < static_cast<int>(work.size()); ++i) {
                if (work[i].done || work[i].process.arrival > time) continue;
                if (chosen < 0 || work[i].process.burst < work[chosen].process.burst ||
                    (work[i].process.burst == work[chosen].process.burst &&
                     (work[i].process.arrival < work[chosen].process.arrival ||
                      (work[i].process.arrival == work[chosen].process.arrival && work[i].process.id < work[chosen].process.id)))) chosen = i;
            }
            if (chosen < 0) {
                int next = 0;
                for (const auto& item : work) if (!item.done && (next == 0 || item.process.arrival < next)) next = item.process.arrival;
                addSlice(gantt, -1, time, next);
                time = next;
                continue;
            }
            auto& item = work[chosen];
            addSlice(gantt, item.process.id, time, time + item.process.burst);
            time += item.process.burst;
            item.completion = time;
            item.done = true;
            ++done;
        }
    } else {
        std::sort(work.begin(), work.end(), [](const WorkProcess& a, const WorkProcess& b) {
            return a.process.arrival != b.process.arrival ? a.process.arrival < b.process.arrival : a.process.id < b.process.id;
        });
        std::deque<int> queue;
        int time = 0;
        int next = 0;
        int done = 0;
        while (done < static_cast<int>(work.size())) {
            while (next < static_cast<int>(work.size()) && work[next].process.arrival <= time) queue.push_back(next++);
            if (queue.empty()) {
                addSlice(gantt, -1, time, work[next].process.arrival);
                time = work[next].process.arrival;
                continue;
            }
            int index = queue.front();
            queue.pop_front();
            int run = std::min(quantum, work[index].remaining);
            addSlice(gantt, work[index].process.id, time, time + run);
            time += run;
            work[index].remaining -= run;
            while (next < static_cast<int>(work.size()) && work[next].process.arrival <= time) queue.push_back(next++);
            if (work[index].remaining > 0) queue.push_back(index);
            else { work[index].completion = time; ++done; }
        }
    }

    if (algo != Algorithm::FCFS) {
        std::vector<WorkProcess> ordered;
        for (const auto& process : list) {
            auto it = std::find_if(work.begin(), work.end(), [&process](const WorkProcess& item) { return item.process.id == process.id; });
            ordered.push_back(*it);
        }
        return finish(ordered, std::move(gantt));
    }
    return finish(work, std::move(gantt));
}
