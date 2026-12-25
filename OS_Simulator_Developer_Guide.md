# OS Resource Management Simulator: Developer Guide

**CPU Scheduling and Deadlock Detection** | Guide for the AI building this project

| Item | Value |
|---|---|
| Course | Operating System (CSC-320) |
| Instructor | Faisal Imran |
| Class | BS(IT) 5-B, Bahria University |
| Language / GUI | C++17 with Qt 6 (Widgets) |
| Platform | Windows 10 / 11, Visual Studio |
| Goal | Build the project exactly as proposed, nothing more, nothing less |

## 0. Instructions to the AI Developer (read first)

1. This guide covers every requirement in the approved proposal (FR-01 to FR-10, NFR-01 to NFR-06). Section 11 maps each requirement to the code that satisfies it.
2. Keep the solution **simple**. A student must be able to read and explain the code. Do not add features that are not listed here (see the out-of-scope list in Section 1).
3. Build in the phases of Section 13, **one phase at a time**, giving complete, compilable code for each file with the file path above each code block.
4. Put all calculations in plain C++ (no Qt) inside the `core/` folder. The GUI only displays results.
5. If a rule is ambiguous, choose the simplest option that still meets the proposal and mention the choice in one sentence.

---

## 1. Project at a Glance

The simulator is a Windows desktop program written in C++. A student can:

- create processes,
- run one of three CPU scheduling algorithms and see a Gantt chart with statistics,
- configure simulated resources (for example printers and scanners),
- let processes request and release those resources,
- detect deadlock between processes.

It teaches OS concepts without building a real operating system.

| In scope (must build) | Out of scope (do NOT build) |
|---|---|
| FCFS, Non-preemptive SJF, Round Robin | Banker's algorithm / deadlock avoidance (explicitly excluded by the proposal) |
| Gantt chart + completion / waiting / turnaround times and averages | Preemptive SJF (SRTF), Priority scheduling, MLFQ |
| Resource configuration, request, release, status table | Real OS features: memory, files, threads, system calls |
| Deadlock detection and clear notification | Saving / loading files, networking, databases |
| Process states: Ready, Running, Waiting, Terminated | Linux / macOS support |
| Input validation, error messages, reset | Fancy animations or themes |
| Simple Qt GUI on Windows | |

---

## 2. Technology Decisions

| Item | Choice | Reason |
|---|---|---|
| Language | C++17, standard library only in core | Required by proposal; keeps core portable and testable |
| GUI | Qt 6 Widgets | Proposal allows Qt 6 or SFML. Qt has tables, buttons, combo boxes, spin boxes and message boxes ready-made; SFML only draws shapes, so every control would be hand-built (more complex) |
| Build | CMake (opens directly in Visual Studio 2022) | Simple, works with Qt 6 and Visual Studio |
| Tests | One console program using `assert()` | No test framework needed; verifies core logic against Section 12 |
| Version control | Git (optional) | Optional in the proposal |

---

## 3. Architecture (NFR-05 Maintainability)

Four separate modules, as the proposal requires: CPU scheduling, resource allocation, deadlock detection, user interface. **Core modules never include Qt headers.**

```text
OSSimulator/
  CMakeLists.txt
  src/
    main.cpp                  // creates QApplication + MainWindow
    core/                     // pure C++, NO Qt includes
      Types.h                 // Process, GanttSlice, results, enums
      Scheduler.h / .cpp      // FCFS, SJF, RR        -> Module A
      ResourceManager.h/.cpp  // resources + requests -> Module B
      DeadlockDetector.h/.cpp // detection algorithm  -> Module C
      Validation.h / .cpp     // input checks, error text
    ui/
      MainWindow.h / .cpp     // two tabs, all widgets, button handlers
      GanttWidget.h / .cpp    // custom QWidget that paints the Gantt chart
  tests/
    core_tests.cpp            // console tests from Section 12
```

| Module | Responsibility | Requirements |
|---|---|---|
| Scheduler | Takes process list, algorithm and quantum; returns Gantt slices, per-process times, averages | FR-01 to FR-04 |
| ResourceManager | Stores resources, allocations, pending requests and process states for the resource tab | FR-05 to FR-07 |
| DeadlockDetector | Reads allocation/request data from ResourceManager and reports deadlocked processes | FR-08, FR-09 |
| Validation | One place for every input rule and error message | FR-10, NFR-03 |
| UI (Qt) | Collects input, calls core, shows tables / Gantt / messages | FR-03, 07, 09, 10; NFR-02 |

---

## 4. Core Data Types (`Types.h`)

```cpp
enum class Algorithm { FCFS, SJF, RR };
enum class PState    { Ready, Running, Waiting, Terminated };

struct Process      { int id; int arrival; int burst; };          // FR-01

struct GanttSlice   { int pid; int start; int end; };              // pid = -1 means IDLE

struct ProcessResult {                                             // one table row (FR-04)
    int id, arrival, burst, completion, turnaround, waiting;
};

struct ScheduleResult {
    std::vector<GanttSlice>    gantt;
    std::vector<ProcessResult> rows;     // same order as the input list
    double avgWaiting = 0, avgTurnaround = 0;
};

struct DeadlockResult { bool deadlock; std::vector<int> pids; };   // FR-08, FR-09
```

---

## 5. Module A: CPU Scheduling (FR-01 to FR-04)

### 5.1 Interface

```cpp
ScheduleResult runSchedule(const std::vector<Process>& list, Algorithm algo, int quantum);
// quantum is used only when algo == Algorithm::RR
```

### 5.2 Formulas (all three algorithms)

| Value | Formula |
|---|---|
| Completion Time (CT) | Clock time when the process finishes its last burst |
| Turnaround Time (TAT) | CT - Arrival Time |
| Waiting Time (WT) | TAT - Burst Time |
| Average WT / TAT | Sum of all WT (or TAT) / number of processes; show 2 decimal places |

### 5.3 Common rules

- Work on a **copy** of the list. Never change the user's original data.
- **Idle time:** if no process has arrived yet, jump the clock to the next arrival and add a Gantt slice with `pid = -1` (shown as IDLE).
- **Tie-breaking:** equal arrival (FCFS) or equal burst (SJF): smaller arrival time first, then smaller ID.
- **Merge slices:** if two consecutive Gantt slices belong to the same process (possible in Round Robin), join them into one.
- Integer time units only. Time starts at 0.

### 5.4 FCFS

```text
sort copy by (arrival, id)
time = 0
for each p in order:
    if time < p.arrival:  add IDLE(time, p.arrival); time = p.arrival
    add slice (p.id, time, time + p.burst)
    time += p.burst;  p.completion = time
```

### 5.5 Non-preemptive SJF

```text
time = 0; done = 0
while done < n:
    ready = all unfinished processes with arrival <= time
    if ready is empty:
        jump to the smallest arrival among unfinished (add IDLE slice); continue
    pick p in ready with smallest burst (tie: smaller arrival, then smaller id)
    add slice (p.id, time, time + p.burst)      // runs to the end, no interruption
    time += p.burst;  p.completion = time;  done++
```

### 5.6 Round Robin (user supplies time quantum `q`)

```text
sort copy by (arrival, id);  queue = empty;  next = 0 (index of next arrival)
time = 0;  done = 0
enqueue every process with arrival <= time (advance 'next')
while done < n:
    if queue is empty:                       // CPU idle
        add IDLE(time, arrival of next); time = that arrival; enqueue arrivals; continue
    p = queue.pop_front()
    run = min(q, p.remaining)
    add slice (p.id, time, time + run);  time += run;  p.remaining -= run
    enqueue every NEW arrival with arrival <= time        // BEFORE re-queuing p
    if p.remaining > 0:  queue.push_back(p)
    else:                p.completion = time; done++
```

**Important rule:** processes that arrive while another is running (up to and including the moment the slice ends) go into the queue **before** the pre-empted process goes to the back. This is the standard textbook convention, and the expected results in Section 12 depend on it.

---

## 6. Module B: Resource Allocation (FR-05 to FR-07)

The Resource tab reuses the same process list created in FR-01 (processes are chosen from a combo box). `ResourceManager` keeps one record per resource type and one record per process.

```cpp
struct Resource { std::string name; int total; int available; };

class ResourceManager {
public:
  void syncProcesses(const std::vector<Process>& list);     // adds missing process rows
  bool addResource(const std::string& name, int total, std::string& err);   // FR-05
  enum class Outcome { Granted, Waiting, Error };
  Outcome request(int pid, int resIdx, int count, std::string& err);   // FR-06
  bool    release(int pid, int resIdx, int count, std::string& err);   // FR-06
  void    terminate(int pid);                                 // frees everything it holds
  // read-only getters for the UI tables (FR-07):
  const std::vector<Resource>& resources() const;
  int  allocation(int pid, int resIdx) const;                 // instances held
  int  pendingCount(int pid) const;
  int  pendingRes(int pid) const;                             // -1 if none
  PState state(int pid) const;
  void reset();
};
```

### 6.1 Rules

- **Configure (FR-05):** name (unique, not empty) + total instances (integer >= 1). Available starts equal to total.
- **Request (FR-06):** if `count <= available`, grant at once (available decreases, allocation increases, state stays Ready). If `count > available`, do **not** grant: save it as the process's single pending request and set state = Waiting.
- A process that is already Waiting or Terminated cannot make another request (return Error).
- A request larger than the resource's **total** can never be satisfied, so reject it as an input error.
- **Release (FR-06):** count must be >= 1 and <= instances the process holds. Add the instances back to available.
- **After every release or terminate** call an internal `grantPending()`: go through Waiting processes in the order they started waiting (FIFO). If its pending request <= available, grant it, clear the pending request and set state = Ready. Repeat until nothing more can be granted.
- **Terminate:** release every instance the process holds, remove its pending request, state = Terminated, then `grantPending()`.
- **Status (FR-07):** for every resource show Total, Allocated (= total - available) and Available.

---

## 7. Module C: Deadlock Detection (FR-08, FR-09)

Resources have several instances (e.g. 2 printers), so use the standard **deadlock detection algorithm** with Allocation and Request data. It is short, correct for multiple instances, and detection only (no Banker's algorithm, no avoidance). Processes waiting for resources held by each other are deadlocked, and the affected processes must be named.

```text
DeadlockResult detect(const ResourceManager& rm):
    work[r]       = available of resource r
    request[p][r] = pending count if p is waiting for r, else 0
    finish[p]     = true if p holds NOTHING (cannot help anyone), otherwise false

    repeat:
        found = false
        for each p with finish[p] == false:
            if request[p][r] <= work[r] for ALL r:
                work[r] += allocation[p][r] for all r     // p could finish and give back
                finish[p] = true;  found = true
    until found == false

    deadlocked = all p with finish[p] == false
    return { deadlocked is not empty, deadlocked }
```

### Notification messages (FR-09)

- No deadlock: `No deadlock detected. The system is safe.`
- Deadlock: `DEADLOCK DETECTED! Processes involved: P1, P2` (shown in red, list every id).
- Run detection when the user presses **Check Deadlock**. Optionally also show the result after a request that ends in Waiting.

---

## 8. Process Management: States

| State | Meaning | Where used |
|---|---|---|
| Ready | Created / arrived and waiting for CPU, or request granted again | Both tabs |
| Running | Currently holds the CPU | Scheduling tab, during step-through |
| Waiting | Blocked on a resource request that cannot be granted yet | Resource tab |
| Terminated | Finished all work (scheduling) or terminated by the user (resources) | Both tabs |

**Scheduling tab states:** after a run, the **Next Step** button walks through the Gantt slices one by one. At each step, the process in the slice is Running; arrived but unfinished processes are Ready; finished ones are Terminated. Before the first step all processes are Ready. This state column is computed in the UI from the Gantt result and does **not** change the resource-tab states, so the two demonstrations never interfere.

---

## 9. GUI Specification (Qt 6 Widgets)

One `QMainWindow` containing a `QTabWidget` with two tabs, plus a **Reset Simulation** button in the toolbar. Use `QGroupBox` sections with clear labels (NFR-02). Keep the default Qt style.

### Tab 1: CPU Scheduling

| Area | Widgets |
|---|---|
| Add Process (FR-01) | `QSpinBox` ID, `QSpinBox` Arrival, `QSpinBox` Burst, button **Add Process** |
| Process list | `QTableWidget`: ID, Arrival, Burst (read-only) |
| Algorithm (FR-02) | `QComboBox`: FCFS / SJF (Non-preemptive) / Round Robin; `QSpinBox` Quantum (enabled only for Round Robin); button **Run Simulation** |
| Gantt chart (FR-03) | `GanttWidget` inside a `QScrollArea` (horizontal scroll) |
| Results (FR-04) | `QTableWidget`: ID, AT, BT, CT, TAT, WT, State; two `QLabel`s: Average Waiting Time, Average Turnaround Time |
| Step-through | Buttons **Next Step** and **Restart Steps** (updates the State column, see Section 8) |

### Tab 2: Resources and Deadlock

| Area | Widgets |
|---|---|
| Configure Resource (FR-05) | `QLineEdit` name, `QSpinBox` instances, button **Add Resource** |
| Resource status (FR-07) | `QTableWidget`: Resource, Total, Allocated, Available |
| Request / Release (FR-06) | `QComboBox` Process, `QComboBox` Resource, `QSpinBox` Count, buttons **Request**, **Release**, **Terminate Process** |
| Process table | `QTableWidget`: Process, State, one column per resource showing held count, and a "Waiting for" column |
| Deadlock (FR-08, 09) | Button **Check Deadlock** and a large `QLabel` for the result (green = safe, red = deadlock) |

### Gantt widget (`GanttWidget : QWidget`, override `paintEvent`)

- Input: vector of `GanttSlice`. Width = total time x 30 px (minimum 600 px); height about 90 px.
- One rectangle per slice with the label `P<id>` centred inside; IDLE slices are grey and labelled "IDLE".
- Repeating colours chosen by `pid % 6`. Draw start/end time numbers under the rectangle edges.
- Call `setMinimumWidth()` and `update()` after each run so the scroll area works.

### Error display

Show every validation error with `QMessageBox::warning(this, "Invalid input", message)`. The core returns the message text; the UI never builds its own error strings. After an error the program state must be unchanged.

---

## 10. Input Validation and Reset (FR-10, NFR-03)

| Input | Rule | Error message |
|---|---|---|
| Process ID | Integer >= 1, unique | Process ID must be a positive number not used before. |
| Arrival time | Integer >= 0 | Arrival time cannot be negative. |
| Burst time | Integer >= 1 (suggested max 1000) | Burst time must be at least 1. |
| Process count | At most 100 | Maximum 100 processes allowed. |
| Run with no processes | List must not be empty | Add at least one process first. |
| Time quantum (RR) | Integer >= 1 | Time quantum must be at least 1. |
| Resource name | Not empty, unique | Resource name is empty or already exists. |
| Resource instances | Integer >= 1 | Instances must be at least 1. |
| Request / release count | Integer >= 1 | Count must be at least 1. |
| Request > total | Count not above resource total | Request exceeds total instances of this resource. |
| Request while waiting / terminated | Not allowed | This process cannot make a request right now. |
| Release > held | Count not above held | Process does not hold that many instances. |
| No process / resource chosen | Combo boxes need a selection | Select a process and a resource first. |

- **Reset Simulation:** clears the process list, all tables, Gantt chart, resources, pending requests and messages, and returns every widget to its start values. The user can then start a new simulation (FR-10).
- **Reliability (NFR-03):** invalid input must never crash the program or corrupt state. Validate **before** changing anything. Use `QSpinBox` ranges as a first guard, but still validate in core. Never divide by zero (no processes = no averages).

---

## 11. Requirements Traceability

| ID | Requirement (short) | Where implemented / how to verify |
|---|---|---|
| FR-01 | Create processes: id, arrival, burst | Tab 1 Add Process + Validation; process appears in list |
| FR-02 | Choose FCFS / non-preemptive SJF / RR | Algorithm combo + `runSchedule()`; quantum box for RR |
| FR-03 | Gantt chart of execution order | `GanttWidget` drawn from `ScheduleResult.gantt` |
| FR-04 | CT, WT, TAT per process + averages | Results table and two average labels |
| FR-05 | Configure resource instances | `ResourceManager::addResource` + Add Resource group |
| FR-06 | Request / release, accept if enough available | `request()`, `release()`, `grantPending()` |
| FR-07 | Show total / allocated / available | Resource status table, refreshed after every action |
| FR-08 | Detect deadlock, identify processes | `DeadlockDetector::detect()` |
| FR-09 | Message: deadlock or not | Result label with messages from Section 7 |
| FR-10 | Validate input, error messages, restart | Validation module + `QMessageBox` + Reset Simulation |
| NFR-01 | Up to 100 processes within seconds | Algorithms O(n^2) or better; RR simulated per slice, not per time unit |
| NFR-02 | Usability: labelled controls and displays | `QGroupBox` titles, labelled buttons, colour-coded result label |
| NFR-03 | Handle bad input without crashing | Validate first; core returns error text; state unchanged |
| NFR-04 | Accurate statistics, allocation, detection | Must pass every test in Section 12 |
| NFR-05 | Separate modules | `core/` (3 logic modules + validation) and `ui/` folders; no Qt in core |
| NFR-06 | Runs on Windows 10/11 | Qt 6 + CMake + Visual Studio; run `windeployqt` on the .exe |
| OS concept 4 | States Ready/Running/Waiting/Terminated | `PState` enum, Section 8 |

---

## 12. Test Cases (expected answers)

Implement these in `tests/core_tests.cpp` with `assert()` and also try them in the GUI. All times are integers.

### 12.1 Scheduling data set

| Process | Arrival | Burst |
|---|---|---|
| P1 | 0 | 5 |
| P2 | 1 | 3 |
| P3 | 2 | 8 |
| P4 | 3 | 6 |

| Algorithm | Gantt order (start-end) | CT P1..P4 | TAT P1..P4 | WT P1..P4 | Avg WT | Avg TAT |
|---|---|---|---|---|---|---|
| FCFS | P1 0-5, P2 5-8, P3 8-16, P4 16-22 | 5, 8, 16, 22 | 5, 7, 14, 19 | 0, 4, 6, 13 | 5.75 | 11.25 |
| SJF (non-preemptive) | P1 0-5, P2 5-8, P4 8-14, P3 14-22 | 5, 8, 22, 14 | 5, 7, 20, 11 | 0, 4, 12, 5 | 5.25 | 10.75 |
| Round Robin q=3 | P1 0-3, P2 3-6, P3 6-9, P4 9-12, P1 12-14, P3 14-17, P4 17-20, P3 20-22 | 14, 6, 22, 20 | 14, 5, 20, 17 | 9, 2, 12, 11 | 8.50 | 14.00 |

### 12.2 More scheduling checks

- **Idle gap:** P1 (arrival 0, burst 2) and P2 (arrival 5, burst 3), any algorithm: Gantt = P1 0-2, IDLE 2-5, P2 5-8. P2: CT 8, TAT 3, WT 0.
- **Single process:** P1 (0, 4): CT 4, TAT 4, WT 0, averages 0.00 and 4.00.
- **RR with q larger than every burst** must give the same result as FCFS.
- **Tie:** P1 (0, 4) and P2 (0, 4) under FCFS: P1 runs first (smaller ID).

### 12.3 Resource and deadlock checks

| Scenario | Steps | Expected |
|---|---|---|
| A: Deadlock | Resources: Printer (1), Scanner (1). Processes P1, P2. P1 requests Printer (granted). P2 requests Scanner (granted). P1 requests Scanner (P1 Waiting). P2 requests Printer (P2 Waiting). | Check Deadlock shows `DEADLOCK DETECTED! Processes involved: P1, P2`. Available = 0 and 0. |
| B: No deadlock | Printer (2). P1 requests 1 (granted). P2 requests 1 (granted). P1 requests 1 more (P1 Waiting). | No deadlock (P2 holds a printer but is not waiting, so it can finish and release). |
| C: Wake-up | Continue scenario B: Terminate P2. | P2 = Terminated; its printer is freed; P1's pending request is granted; P1 = Ready; Printer available = 0, allocated 2. |
| D: Errors | Request 3 of Printer (total 2). Release 1 when holding 0. Add resource with 0 instances. | Each is rejected with the message from Section 10 and nothing changes. |

---

## 13. Build Plan (give the AI one phase at a time)

| Phase | Deliverable | Done when |
|---|---|---|
| 1 | `Types.h`, Validation, Scheduler + console tests for 12.1 and 12.2 | All scheduling asserts pass |
| 2 | ResourceManager + DeadlockDetector + console tests for 12.3 | Scenarios A to D pass |
| 3 | `CMakeLists.txt`, MainWindow with both tabs, forms and tables (no Gantt yet) | Window opens, data can be added, results appear in tables |
| 4 | GanttWidget + Next Step / Restart Steps state display | Gantt matches 12.1 for all three algorithms |
| 5 | Error dialogs, Reset Simulation, colour messages, Resource tab refresh logic | All Section 10 rules work; no crash on bad input |
| 6 | Final review against Section 11 and the checklist below | Every box ticked |

### `CMakeLists.txt` starting point

```cmake
cmake_minimum_required(VERSION 3.21)
project(OSSimulator LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(core src/core/Scheduler.cpp src/core/ResourceManager.cpp
                 src/core/DeadlockDetector.cpp src/core/Validation.cpp)
target_include_directories(core PUBLIC src)

add_executable(OSSimulator WIN32 src/main.cpp src/ui/MainWindow.cpp src/ui/GanttWidget.cpp)
target_link_libraries(OSSimulator PRIVATE core Qt6::Widgets)

add_executable(core_tests tests/core_tests.cpp)
target_link_libraries(core_tests PRIVATE core)
```

### Final acceptance checklist

- [ ] Three algorithms produce exactly the numbers in Section 12.1.
- [ ] Gantt chart is drawn with IDLE gaps, labels and time marks.
- [ ] Averages shown with 2 decimals; no divide-by-zero.
- [ ] Resources can be added; status table shows total / allocated / available and updates after every action.
- [ ] Request grants when enough, otherwise process becomes Waiting; release and terminate wake waiting processes.
- [ ] Deadlock check names the processes and shows the correct message in both outcomes.
- [ ] All four states (Ready, Running, Waiting, Terminated) are visible somewhere in the GUI.
- [ ] Every invalid input is refused with a clear message; program never crashes; Reset Simulation works.
- [ ] 100 processes run in well under a few seconds.
- [ ] `core/` contains no Qt includes; builds and runs on Windows 10/11 with Visual Studio.
- [ ] No Banker's algorithm and no extra algorithms were added.

---

## 14. Working Rules for the AI Developer

- Give full file contents, not fragments, so the student can paste and compile. State the file path above each code block.
- Add short comments explaining each algorithm step; the student must be able to explain the code to the instructor.
- Prefer plain loops and `std::vector`, `std::queue`, `std::sort`. Avoid templates, deep inheritance, and external libraries other than Qt.
- Keep functions short (under about 40 lines) and files under about 300 lines.
- If a rule is ambiguous, choose the simplest option that still meets the proposal and mention the choice in one sentence.
- After each phase, list how to build and run it (Visual Studio: open the folder, select the Qt kit, build; or run `windeployqt` for the .exe).
