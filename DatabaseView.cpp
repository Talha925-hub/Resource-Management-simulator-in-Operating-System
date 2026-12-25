#include "DatabaseView.h"

#include "ui/Theme.h"

#include <QPainter>

namespace syncsim {

DatabaseView::DatabaseView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(250, 190);
}

void DatabaseView::setAccess(const std::vector<int>& readerPids, int writerPid) {
    readers_ = readerPids;
    writerPid_ = writerPid;
    update();
}

void DatabaseView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRect database = rect().adjusted(35, 38, -35, -25);
    painter.setPen(QPen(writerPid_ != 0 ? QColor("#f59e0b") : QColor("#94a3b8"), 3));
    painter.setBrush(QColor("#f8fafc"));
    painter.drawRoundedRect(database, 16, 16);
    painter.setPen(QColor("#1e293b"));
    painter.setFont(QFont("Segoe UI", 13, QFont::Bold));
    painter.drawText(QRect(database.left(), database.top() + 8,
                           database.width(), 26), Qt::AlignCenter, "Database");

    if (writerPid_ != 0) {
        painter.setBrush(Theme::processColor(writerPid_));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(database.center() + QPoint(0, 12), 21, 21);
        painter.setPen(QColor("#0f172a"));
        painter.drawText(QRect(database.center().x() - 25,
                               database.center().y() + 35, 50, 20),
                         Qt::AlignCenter, QString("P%1 writing").arg(writerPid_));
    } else {
        const int radius = 23;
        const int centerX = database.center().x();
        const int centerY = database.center().y() + 15;
        const int spread = qMin(75, database.width() / 3);
        for (std::size_t i = 0; i < readers_.size(); ++i) {
            const int x = centerX + (static_cast<int>(i) -
                                     static_cast<int>(readers_.size() - 1) / 2) *
                                        spread / qMax(1, static_cast<int>(readers_.size() - 1));
            painter.setBrush(Theme::processColor(readers_[i]));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(QPoint(x, centerY), radius, radius);
            painter.setPen(QColor("#0f172a"));
            painter.drawText(QRect(x - 20, centerY + 24, 40, 18),
                             Qt::AlignCenter, QString("P%1").arg(readers_[i]));
        }
    }
}

} // namespace syncsim
