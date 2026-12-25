# OS Resource Management Simulator

A C++17 and Qt 6 Widgets desktop simulator for CPU scheduling, resource allocation, and deadlock detection. The core logic is pure standard C++ and is tested independently from the GUI.

## Features

- FCFS, non-preemptive SJF, and Round Robin scheduling
- Gantt chart with idle periods and completion, turnaround, and waiting times
- Resource configuration, request, release, termination, and FIFO wake-up
- Multiple-instance deadlock detection
- Ready, Running, Waiting, and Terminated process states
- Input validation and Reset Simulation

## Build the core tests

From the project directory:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

The same project opens in Visual Studio 2022 with the CMake workflow. When Qt 6 is installed and discoverable by CMake, the `OSSimulator` GUI target is enabled automatically. Otherwise, the core test target still builds so the scheduling and deadlock logic can be verified without Qt.

For a Qt build, configure CMake with the Qt installation prefix when needed:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\mingw_64"
cmake --build build
```

Run `OSSimulator.exe` after a successful Qt build. For a distributable Windows folder, run `windeployqt` against the executable from the Qt kit.
