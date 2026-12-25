#include "SimulationStrip.h"
#include "Theme.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <algorithm>

SimulationStrip::SimulationStrip(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(74);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(12);

    auto* cpu = new QFrame;
    cpu->setStyleSheet("QFrame { background:#f8fafc; border:1px solid #dfe6ef; border-radius:8px; }");
    auto* cpuLayout = new QVBoxLayout(cpu);
    cpuLayout->setContentsMargins(10, 5, 10, 5);
    cpuLayout->setSpacing(4);
    cpuName_ = new QLabel("CPU  -  IDLE");
    cpuName_->setStyleSheet("font-size:13px; font-weight:700; color:#1e293b;");
    cpuProgress_ = new QProgressBar;
    cpuProgress_->setTextVisible(true);
    cpuProgress_->setMinimum(0);
    cpuProgress_->setMaximum(100);
    cpuProgress_->setValue(0);
    cpuProgress_->setFixedHeight(10);
    cpuLayout->addWidget(cpuName_);
    cpuLayout->addWidget(cpuProgress_);

    auto* ready = new QFrame;
    ready->setStyleSheet("QFrame { background:#f8fafc; border:1px solid #dfe6ef; border-radius:8px; }");
    auto* readyLayout = new QVBoxLayout(ready);
    readyLayout->setContentsMargins(10, 5, 10, 5);
    readyQueue_ = new QLabel("Ready: none");
    readyQueue_->setStyleSheet("font-size:12px; color:#475569;");
    readyLayout->addWidget(new QLabel("READY QUEUE"));
    readyLayout->addWidget(readyQueue_);

    clockLabel_ = new QLabel("T = 0");
    clockLabel_->setAlignment(Qt::AlignCenter);
    clockLabel_->setMinimumWidth(92);
    clockLabel_->setStyleSheet("background:#1e293b; color:white; border-radius:8px;"
                               "font-size:16px; font-weight:700; padding:16px;");

    layout->addWidget(cpu, 2);
    layout->addWidget(ready, 3);
    layout->addWidget(clockLabel_);
}

void SimulationStrip::updateForClock(int clock, const std::vector<Process>& processes,
                                     const std::vector<GanttSlice>& slices) {
    clockLabel_->setText(QString("T = %1").arg(clock));

    const GanttSlice* active = nullptr;
    for (const auto& slice : slices) {
        if (clock >= slice.start && clock < slice.end) { active = &slice; break; }
    }

    if (!active || active->pid < 0) {
        cpuName_->setText("CPU  -  IDLE");
        cpuProgress_->setValue(0);
        cpuProgress_->setStyleSheet("QProgressBar { border:0; background:#e2e8f0; border-radius:5px; }"
                                    "QProgressBar::chunk { background:#94a3b8; border-radius:5px; }");
    } else {
        int remaining = active->end - clock;
        int duration = std::max(1, active->end - active->start);
        int percent = std::clamp((remaining * 100) / duration, 0, 100);
        cpuName_->setText(QString("CPU  -  P%1").arg(active->pid));
        cpuProgress_->setValue(percent);
        QColor color = Theme::processColor(active->pid);
        cpuProgress_->setStyleSheet(QString("QProgressBar { border:0; background:#e2e8f0; border-radius:5px; }"
                                            "QProgressBar::chunk { background:%1; border-radius:5px; }")
                                        .arg(color.name()));
    }

    QStringList ready;
    for (const auto& process : processes) {
        if (process.arrival > clock) continue;
        bool finished = false;
        bool running = false;
        for (const auto& slice : slices) {
            if (slice.pid == process.id && clock >= slice.end) finished = true;
            if (slice.pid == process.id && clock >= slice.start && clock < slice.end) running = true;
        }
        if (!finished && !running) ready << QString("P%1").arg(process.id);
    }
    readyQueue_->setText(ready.isEmpty() ? "Ready: none" : "Ready: " + ready.join("  "));
}
