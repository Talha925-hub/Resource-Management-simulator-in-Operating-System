cmake_minimum_required(VERSION 3.21)
project(OSSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(core
    src/core/Scheduler.cpp
    src/core/ResourceManager.cpp
    src/core/DeadlockDetector.cpp
    src/core/Validation.cpp
    src/core/sync/CriticalSection.cpp
    src/core/sync/CriticalSectionSteps.cpp
    src/core/sync/ProducerConsumer.cpp
    src/core/sync/ReadersWriters.cpp
    src/core/sync/ReadersWritersSteps.cpp
    src/core/sync/DiningPhilosophers.cpp
    src/core/sync/DiningPhilosophersSteps.cpp
    src/core/sync/Monitor.cpp
)
target_include_directories(core PUBLIC src)

add_executable(core_tests tests/core_tests.cpp)
target_link_libraries(core_tests PRIVATE core)

add_executable(sync_tests tests/sync_tests.cpp)
target_link_libraries(sync_tests PRIVATE core)

find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)
    add_executable(OSSimulator WIN32
        src/main.cpp
        src/ui/MainWindow.cpp
        src/ui/GanttWidget.cpp
        src/ui/SimulationStrip.cpp
        src/ui/ResourceGraphWidget.cpp
        src/ui/sync/SyncTab.cpp
        src/ui/sync/InfoPanel.cpp
        src/ui/sync/SyncSimulationPage.cpp
        src/ui/sync/SyncSimulationPageActions.cpp
        src/ui/sync/CodePanel.cpp
        src/ui/sync/VariablePanel.cpp
        src/ui/sync/CriticalSectionView.cpp
        src/ui/sync/ClassicProblemsPage.cpp
        src/ui/sync/ClassicProblemsPageActions.cpp
        src/ui/sync/BufferView.cpp
        src/ui/sync/DatabaseView.cpp
        src/ui/sync/PhilosophersView.cpp
        src/ui/sync/MonitorPage.cpp
        src/ui/sync/MonitorPageActions.cpp
        src/ui/sync/MonitorView.cpp
    )
    target_link_libraries(OSSimulator PRIVATE core Qt6::Widgets)
else()
    message(STATUS "Qt6 was not found; only core_tests will be built.")
endif()

enable_testing()
add_test(NAME core_tests COMMAND core_tests)
add_test(NAME sync_tests COMMAND sync_tests)
