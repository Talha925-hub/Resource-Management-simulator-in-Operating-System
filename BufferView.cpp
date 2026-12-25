#include "BufferView.h"

#include <QPainter>

namespace syncsim {

BufferView::BufferView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(250, 150);
}

void BufferView::setItems(const std::deque<int>& items, bool failed) {
    items_ = items;
    failed_ = failed;
    update();
}

void BufferView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QColor("#1e293b"));
    painter.setFont(QFont("Segoe UI", 13, QFont::Bold));
    painter.drawText(QRect(0, 5, width(), 25), Qt::AlignCenter, "Bounded Buffer (size 3)");

    const int gap = 10;
    const int slotWidth = (width() - 50 - gap * 2) / 3;
    const int left = (width() - (slotWidth * 3 + gap * 2)) / 2;
    for (int i = 0; i < 3; ++i) {
        QRect slot(left + i * (slotWidth + gap), 55, slotWidth, 54);
        const bool filled = i < static_cast<int>(items_.size());
        painter.setPen(QPen(failed_ ? QColor("#ef4444") : QColor("#94a3b8"), 2));
        painter.setBrush(filled ? QColor("#dbeafe") : QColor("#f8fafc"));
        painter.drawRoundedRect(slot, 8, 8);
        painter.setPen(QColor("#334155"));
        painter.setFont(QFont("Segoe UI", 12, QFont::DemiBold));
        painter.drawText(slot, Qt::AlignCenter,
                         filled ? QString::number(items_[static_cast<std::size_t>(i)])
                                : "empty");
    }
}

} // namespace syncsim
