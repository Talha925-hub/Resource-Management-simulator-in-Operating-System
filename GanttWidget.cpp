#include "GanttWidget.h"
#include "Theme.h"
#include <QLinearGradient>
#include <QPainter>
#include <algorithm>

GanttWidget::GanttWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(146);
    setMinimumWidth(600);
}

void GanttWidget::setSlices(const std::vector<GanttSlice>& slices) {
    slices_ = slices;
    int timelineEnd = 20;
    for (const auto& slice : slices) timelineEnd = std::max(timelineEnd, slice.end);
    setMinimumWidth(std::max(600, timelineEnd * 52));
    setMinimumHeight(146);
    clock_ = -1;
    update();
}

void GanttWidget::setClock(int clock) { clock_ = clock; update(); }
void GanttWidget::showFull() { clock_ = -1; update(); }

void GanttWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int top = 18;
    const int height = 58;
    const int leftMargin = 38;
    const int rightMargin = 38;
    int timelineEnd = 20;
    for (const auto& slice : slices_) timelineEnd = std::max(timelineEnd, slice.end);
    const double scale = static_cast<double>(std::max(300, width() - leftMargin - rightMargin))
                         / std::max(1, timelineEnd);

    painter.fillRect(rect(), QColor("#FFFFFF"));
    painter.setFont(QFont("Segoe UI", 10, QFont::DemiBold));

    for (const auto& slice : slices_) {
        int left = leftMargin + static_cast<int>(slice.start * scale);
        int fullWidth = std::max(24, static_cast<int>((slice.end - slice.start) * scale));
        int sliceWidth = fullWidth;
        if (clock_ >= 0) {
            sliceWidth = std::max(0, static_cast<int>((std::min(clock_, slice.end) - slice.start) * scale));
        }
        if (clock_ >= 0 && clock_ <= slice.start) continue;

        QColor base = slice.pid < 0 ? QColor("#CBD5E1") : Theme::processColor(slice.pid);
        QLinearGradient gradient(left, top, left + sliceWidth, top + height);
        gradient.setColorAt(0, base.lighter(108));
        gradient.setColorAt(1, base);
        painter.setBrush(gradient);
        painter.setPen(QPen(QColor("#FFFFFF"), 1));
        painter.drawRoundedRect(left + 2, top, std::max(4, sliceWidth - 4), height, 8, 8);
        painter.setFont(QFont("Segoe UI", 11, QFont::Bold));
        painter.setPen(slice.pid < 0 ? QColor("#334155") : QColor("#FFFFFF"));
        painter.drawText(QRect(left + 4, top, std::max(4, sliceWidth - 8), height),
                         Qt::AlignCenter, slice.pid < 0 ? "IDLE" : QString("P%1").arg(slice.pid));
    }

    const int axisY = top + height + 14;
    painter.setPen(QPen(QColor("#94A3B8"), 2));
    painter.drawLine(leftMargin, axisY, width() - rightMargin, axisY);

    std::vector<int> boundaries;
    for (const auto& slice : slices_) {
        boundaries.push_back(slice.start);
        boundaries.push_back(slice.end);
    }
    std::sort(boundaries.begin(), boundaries.end());
    boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());

    int lastRight = -100;
    painter.setFont(QFont("Segoe UI", 9, QFont::DemiBold));
    for (int time : boundaries) {
        int x = leftMargin + static_cast<int>(time * scale);
        painter.setPen(QPen(QColor("#64748B"), 2));
        painter.drawLine(x, axisY - 5, x, axisY + 5);
        QRect label(x - 20, axisY + 8, 40, 20);
        if (label.left() >= lastRight) {
            painter.setPen(QColor("#334155"));
            painter.drawText(label, Qt::AlignCenter, QString::number(time));
            lastRight = label.right() + 4;
        }
    }

    if (clock_ >= 0) {
        int x = leftMargin + static_cast<int>(std::min(clock_, timelineEnd) * scale);
        painter.setPen(QPen(QColor("#DC2626"), 2));
        painter.drawLine(x, 8, x, axisY);
        painter.setBrush(QColor("#DC2626"));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPoint(x, 8), 4, 4);
        painter.setPen(QColor("#DC2626"));
        painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter.drawText(QRect(x - 28, axisY + 25, 56, 18),
                         Qt::AlignCenter, QString("T = %1").arg(clock_));
    }
}
