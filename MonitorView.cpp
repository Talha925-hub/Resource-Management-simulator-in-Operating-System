#include "MonitorView.h"

#include "ui/Theme.h"

#include <QPainter>

namespace syncsim {

MonitorView::MonitorView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(320, 330);
}

void MonitorView::setEngine(const MonitorEngine* engine) {
    engine_ = engine;
    update();
}

void MonitorView::paintEvent(QPaintEvent*) {
    if (!engine_) return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRect monitor = rect().adjusted(12, 12, -12, -12);
    painter.setPen(QPen(QColor("#93c5fd"), 3));
    painter.setBrush(QColor("#eff6ff"));
    painter.drawRoundedRect(monitor, 16, 16);
    painter.setPen(QColor("#1e293b"));
    painter.setFont(QFont("Segoe UI", 15, QFont::Bold));
    painter.drawText(QRect(monitor.left(), monitor.top() + 8,
                           monitor.width(), 28), Qt::AlignCenter, "Monitor");

    const auto& buffer = engine_->buffer();
    const int slotWidth = qMin(62, (monitor.width() - 70) / 3);
    const int bufferWidth = slotWidth * 3 + 16 * 2;
    const int left = monitor.center().x() - bufferWidth / 2;
    painter.setPen(QColor("#334155"));
    painter.setFont(QFont("Segoe UI", 10, QFont::DemiBold));
    painter.drawText(QRect(left, monitor.top() + 47, bufferWidth, 20),
                     Qt::AlignCenter, "Shared Buffer");
    for (int i = 0; i < 3; ++i) {
        QRect slot(left + i * (slotWidth + 16), monitor.top() + 70,
                   slotWidth, 38);
        const bool filled = i < static_cast<int>(buffer.size());
        painter.setPen(QPen(QColor("#94a3b8"), 1));
        painter.setBrush(filled ? QColor("#dbeafe") : QColor("#ffffff"));
        painter.drawRoundedRect(slot, 6, 6);
        painter.setPen(QColor("#334155"));
        painter.drawText(slot, Qt::AlignCenter,
                         filled ? QString::number(buffer[static_cast<std::size_t>(i)])
                                : "empty");
    }

    const int owner = engine_->ownerPid();
    painter.setPen(QColor("#334155"));
    painter.drawText(QRect(monitor.left() + 12, monitor.top() + 120,
                           monitor.width() - 24, 23), Qt::AlignCenter,
                     owner == 0 ? "Active inside: none"
                                : QString("Active inside: P%1").arg(owner));
    if (owner != 0) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::processColor(owner));
        painter.drawEllipse(QPoint(monitor.center().x(), monitor.top() + 157),
                            16, 16);
        painter.setPen(QColor("#0f172a"));
        painter.drawText(QRect(monitor.center().x() - 25, monitor.top() + 175,
                               50, 18), Qt::AlignCenter, QString("P%1").arg(owner));
    }

    const int columnWidth = (monitor.width() - 38) / 2;
    const int firstX = monitor.left() + 12;
    const int secondX = monitor.center().x() + 7;
    const int y = monitor.bottom() - 100;
    painter.setPen(QPen(QColor("#cbd5e1"), 1));
    painter.setBrush(QColor("#ffffff"));
    painter.drawRoundedRect(QRect(firstX, y, columnWidth, 82), 8, 8);
    painter.drawRoundedRect(QRect(secondX, y, columnWidth, 82), 8, 8);
    painter.setPen(QColor("#334155"));
    painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
    painter.drawText(QRect(firstX, y + 5, columnWidth, 20),
                     Qt::AlignCenter, "Entry Queue");
    painter.drawText(QRect(secondX, y + 5, columnWidth, 20),
                     Qt::AlignCenter, "Condition Queues");
    painter.setFont(QFont("Segoe UI", 9));
    QString entry = "empty";
    if (!engine_->entryQueue().empty()) {
        entry.clear();
        for (int pid : engine_->entryQueue()) entry += QString("P%1 ").arg(pid);
    }
    painter.drawText(QRect(firstX + 4, y + 28, columnWidth - 8, 42),
                     Qt::AlignCenter, entry);
    QString notFull = "notFull: ";
    QString notEmpty = "notEmpty: ";
    for (int pid : engine_->notFullQueue()) notFull += QString("P%1 ").arg(pid);
    for (int pid : engine_->notEmptyQueue()) notEmpty += QString("P%1 ").arg(pid);
    if (engine_->notFullQueue().empty()) notFull += "empty";
    if (engine_->notEmptyQueue().empty()) notEmpty += "empty";
    painter.drawText(QRect(secondX + 4, y + 27, columnWidth - 8, 24),
                     Qt::AlignCenter, notFull);
    painter.drawText(QRect(secondX + 4, y + 52, columnWidth - 8, 24),
                     Qt::AlignCenter, notEmpty);
}

} // namespace syncsim
