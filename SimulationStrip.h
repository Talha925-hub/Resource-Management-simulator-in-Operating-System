#pragma once

#include "core/Types.h"
#include <QWidget>
#include <vector>

class QFrame;
class QLabel;
class QProgressBar;

class SimulationStrip : public QWidget {
    Q_OBJECT
public:
    explicit SimulationStrip(QWidget* parent = nullptr);
    void updateForClock(int clock, const std::vector<Process>& processes,
                        const std::vector<GanttSlice>& slices);
private:
    QLabel* cpuName_;
    QProgressBar* cpuProgress_;
    QLabel* readyQueue_;
    QLabel* clockLabel_;
};
