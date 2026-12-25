#include "PhilosophersView.h"

#include "ui/Theme.h"

#include <QPainter>
#include <cmath>

namespace syncsim {

PhilosophersView::PhilosophersView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(300, 290);
}

void PhilosophersView::setEngine(const DiningPhilosophersEngine* engine) {
    engine_ = engine;
    update();
}

void PhilosophersView::paintEvent(QPaintEvent*) {
    if (!engine_) return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPoint center(width() / 2, height() / 2 + 5);
    const int tableRadius = qMin(width(), height()) / 4;
    painter.setPen(QPen(QColor("#cbd5e1"), 3));
    painter.setBrush(QColor("#f8fafc"));
    painter.drawEllipse(center, tableRadius, tableRadius);

    const auto& owners = engine_->chopstickOwners();
    for (int i = 0; i < 5; ++i) {
        const double angle = -1.57079632679 + i * 1.25663706144;
        const int x = center.x() + static_cast<int>(std::cos(angle) * tableRadius * 1.45);
        const int y = center.y() + static_cast<int>(std::sin(angle) * tableRadius * 1.45);
        const auto state = engine_->philosopherState(i + 1);
        const QColor color = state == PhilosopherState::Eating
                                 ? QColor("#22c55e")
                                 : state == PhilosopherState::Hungry
                                       ? QColor("#f59e0b")
                                       : QColor("#94a3b8");
        painter.setPen(QPen(Theme::processColor(i + 1), 2));
        painter.setBrush(color);
        painter.drawEllipse(QPoint(x, y), 22, 22);
        painter.setPen(QColor("#0f172a"));
        painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter.drawText(QRect(x - 25, y + 24, 50, 18), Qt::AlignCenter,
                         QString("P%1").arg(i + 1));

        const bool held = owners[static_cast<std::size_t>(i)] >= 0;
        const double forkAngle = -1.57079632679 + (i + 0.5) * 1.25663706144;
        int fx = center.x() + static_cast<int>(std::cos(forkAngle) * tableRadius * 0.78);
        int fy = center.y() + static_cast<int>(std::sin(forkAngle) * tableRadius * 0.78);
        if (held) {
            const double ownerAngle = -1.57079632679 +
                (owners[static_cast<std::size_t>(i)] - 1) * 1.25663706144;
            fx = center.x() + static_cast<int>(std::cos(ownerAngle) * tableRadius * 0.78);
            fy = center.y() + static_cast<int>(std::sin(ownerAngle) * tableRadius * 0.78);
        }
        painter.setPen(QPen(held ? Theme::processColor(owners[static_cast<std::size_t>(i)])
                                 : QColor("#64748b"),
                            5, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPoint(fx - 5, fy - 7), QPoint(fx + 5, fy + 7));
    }
    painter.setPen(QColor("#334155"));
    painter.setFont(QFont("Segoe UI", 11, QFont::DemiBold));
    painter.drawText(QRect(center.x() - 55, center.y() - 13, 110, 26),
                     Qt::AlignCenter, "Dining Table");
}

} // namespace syncsim
