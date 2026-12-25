#include "CriticalSectionView.h"

#include "ui/Theme.h"

#include <QPainter>

namespace syncsim {

CriticalSectionView::CriticalSectionView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(270, 230);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CriticalSectionView::setProcesses(const std::vector<SyncProcess>& processes,
                                       bool violation) {
    processes_ = processes;
    violation_ = violation;
    update();
}

void CriticalSectionView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect box = rect().adjusted(20, 46, -20, -35);
    painter.setPen(QPen(violation_ ? QColor("#dc2626") : QColor("#93c5fd"), 3));
    painter.setBrush(violation_ ? QColor("#fef2f2") : QColor("#eff6ff"));
    painter.drawRoundedRect(box, 14, 14);
    painter.setPen(QColor("#1e293b"));
    painter.setFont(QFont("Segoe UI", 13, QFont::Bold));
    painter.drawText(QRect(box.left(), box.top() + 10, box.width(), 26),
                     Qt::AlignCenter, "Critical Section");

    const int count = static_cast<int>(processes_.size());
    for (int i = 0; i < count; ++i) {
        const SyncProcess& process = processes_[static_cast<std::size_t>(i)];
        const bool inside = process.insideCritical;
        const int x = inside ? box.center().x() :
                      (count == 1 ? box.center().x() :
                       (i == 0 ? box.left() + 48 : box.right() - 48));
        const int y = inside ? box.center().y() : box.bottom() - 38;
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::processColor(process.pid));
        painter.drawEllipse(QPoint(x, y), 19, 19);
        painter.setPen(QColor("#0f172a"));
        painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter.drawText(QRect(x - 25, y + 22, 50, 20), Qt::AlignCenter,
                         QString::fromStdString(process.name));
    }

    painter.setPen(QColor("#64748b"));
    painter.setFont(QFont("Segoe UI", 9));
    painter.drawText(QRect(0, 7, width(), 24), Qt::AlignCenter,
                     "Process tokens enter and leave the shared region");
}

} // namespace syncsim
