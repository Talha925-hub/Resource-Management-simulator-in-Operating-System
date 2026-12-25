#include "ResourceGraphWidget.h"
#include "Theme.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <QVariantAnimation>
#include <algorithm>
#include <cmath>

namespace {
QString stateLabel(PState state) {
    switch (state) {
        case PState::Ready: return "Ready";
        case PState::Running: return "Running";
        case PState::Waiting: return "Waiting";
        case PState::Terminated: return "Terminated";
    }
    return "Ready";
}

// Finds where a line from the rectangle centre reaches its outline.
QPointF rectIntersection(const QRectF& rect, const QPointF& from, const QPointF& toward) {
    QPointF direction = toward - from;
    if (std::hypot(direction.x(), direction.y()) < 0.001)
        return rect.center();

    const double cx = rect.center().x();
    const double cy = rect.center().y();
    const double dx = from.x() - cx;
    const double dy = from.y() - cy;
    const double tx = std::abs(dx) > 0.001 ? (rect.width() * 0.5) / std::abs(dx) : 100000.0;
    const double ty = std::abs(dy) > 0.001 ? (rect.height() * 0.5) / std::abs(dy) : 100000.0;
    const double t = std::min(tx, ty);
    return QPointF(cx + dx * t, cy + dy * t);
}

// Finds the point where a line crosses a circle boundary.
QPointF circleIntersection(const QPointF& centre, double radius,
                           const QPointF& toward) {
    QPointF direction = toward - centre;
    double length = std::hypot(direction.x(), direction.y());
    if (length < 0.001) return centre;
    return centre + direction * (radius / length);
}

void drawArrow(QPainter& painter, const QPointF& tip, const QPointF& from,
               const QColor& colour, bool filled, bool dashed) {
    QPointF direction = tip - from;
    double length = std::hypot(direction.x(), direction.y());
    if (length < 0.001) return;
    direction /= length;
    QPointF perpendicular(-direction.y(), direction.x());

    painter.setPen(QPen(colour, dashed ? 1.6 : 1.6,
                        dashed ? Qt::DashLine : Qt::SolidLine,
                        Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);

    // The caller draws the curved path; this helper only paints the arrowhead.
    painter.setPen(Qt::NoPen);
    painter.setBrush(filled ? colour : Qt::white);
    QPointF base = tip - direction * 10.0;
    QPolygonF arrow;
    arrow << tip << base + perpendicular * 4.5 << base - perpendicular * 4.5;
    painter.drawPolygon(arrow);
}
}

ResourceGraphWidget::ResourceGraphWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(340);
    setMouseTracking(true);

    pulse_ = new QVariantAnimation(this);
    pulse_->setStartValue(120);
    pulse_->setEndValue(255);
    pulse_->setDuration(900);
    pulse_->setLoopCount(-1);
    connect(pulse_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        pulseValue_ = value.toInt();
        update();
    });
}

void ResourceGraphWidget::setModel(const ResourceManager* resources,
                                   const std::vector<int>* processIds) {
    resources_ = resources;
    processIds_ = processIds;

    // A new action clears the previous deadlock highlight until Check Deadlock is pressed.
    deadlockPids_.clear();
    pulse_->stop();

    int processCount = processIds_ ? static_cast<int>(processIds_->size()) : 0;
    int resourceCount = resources_ ? static_cast<int>(resources_->resources().size()) : 0;
    int requiredNodes = std::max(processCount, resourceCount);
    setMinimumWidth(std::max(600, 80 + requiredNodes * 140));
    update();
}

void ResourceGraphWidget::setDeadlockPids(const std::vector<int>& pids) {
    deadlockPids_ = pids;
    if (pids.empty()) pulse_->stop();
    else if (pulse_->state() != QVariantAnimation::Running) pulse_->start();
    update();
}

void ResourceGraphWidget::mouseMoveEvent(QMouseEvent* event) {
    if (!resources_ || !processIds_) {
        QToolTip::hideText();
        QWidget::mouseMoveEvent(event);
        return;
    }

    for (const auto& node : processNodes_) {
        if (node.second.contains(event->position())) {
            int pid = node.first;
            QString held;
            QString waiting;
            for (int r = 0; r < static_cast<int>(resources_->resources().size()); ++r) {
                int count = resources_->allocation(pid, r);
                if (count > 0)
                    held += QString("%1 x%2, ")
                        .arg(QString::fromStdString(resources_->resources()[r].name)).arg(count);
                if (resources_->pendingRes(pid) == r)
                    waiting = QString("%1 x%2")
                        .arg(QString::fromStdString(resources_->resources()[r].name))
                        .arg(resources_->pendingCount(pid));
            }
            if (held.isEmpty()) held = "none";
            else held.chop(2);
            if (waiting.isEmpty()) waiting = "none";
            QToolTip::showText(event->globalPosition().toPoint(),
                QString("P%1\nState: %2\nHeld: %3\nWaiting: %4")
                    .arg(pid).arg(stateLabel(resources_->state(pid)))
                    .arg(held).arg(waiting), this);
            return;
        }
    }

    for (const auto& node : resourceNodes_) {
        if (node.second.contains(event->position())) {
            const auto& resource = resources_->resources()[node.first];
            int allocated = resource.total - resource.available;
            QToolTip::showText(event->globalPosition().toPoint(),
                QString("%1\nTotal: %2\nAllocated: %3\nAvailable: %4")
                    .arg(QString::fromStdString(resource.name))
                    .arg(resource.total).arg(allocated).arg(resource.available), this);
            return;
        }
    }
    QToolTip::hideText();
    QWidget::mouseMoveEvent(event);
}

void ResourceGraphWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.fillRect(rect(), QColor("#FFFFFF"));

    painter.setFont(QFont("Segoe UI", 12, QFont::DemiBold));
    painter.setPen(QColor("#1B2540"));
    painter.drawText(QRect(18, 12, 270, 24),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     "Resource Allocation Graph");

    // Compact legend in the top-right of the canvas.
    const int legendW = 540;
    QRect legend(width() - legendW - 18, 10, legendW, 58);
    painter.setBrush(QColor("#FFFFFF"));
    painter.setPen(QPen(QColor("#E2E8F0"), 1));
    painter.drawRoundedRect(legend, 8, 8);
    painter.setFont(QFont("Segoe UI", 8));
    painter.setPen(QColor("#44506B"));
    int lx = legend.left() + 10;
    const int ly = legend.top() + 16;

    painter.setBrush(QColor("#FFFFFF"));
    painter.setPen(QPen(QColor("#2563EB"), 1.6));
    painter.drawEllipse(QPoint(lx + 8, ly), 7, 7);
    painter.setPen(QColor("#44506B"));
    painter.drawText(lx + 20, ly - 7, 58, 14, Qt::AlignLeft | Qt::AlignVCenter, "Process");
    lx += 78;

    painter.setBrush(QColor("#EAF0F7"));
    painter.setPen(QPen(QColor("#1F3A5F"), 1.6));
    painter.drawRoundedRect(lx, ly - 8, 26, 16, 3, 3);
    painter.setBrush(QColor("#44506B"));
    painter.drawEllipse(QPoint(lx + 8, ly), 3, 3);
    painter.setBrush(QColor("#FFFFFF"));
    painter.drawEllipse(QPoint(lx + 18, ly), 3, 3);
    painter.setPen(QColor("#44506B"));
    painter.drawText(lx + 32, ly - 7, 72, 14, Qt::AlignLeft | Qt::AlignVCenter, "Resource");
    lx += 108;

    painter.setPen(QPen(QColor("#44506B"), 1.6));
    painter.drawLine(lx, ly, lx + 34, ly);
    painter.setBrush(QColor("#44506B"));
    painter.setPen(Qt::NoPen);
    painter.drawPolygon(QPolygonF({QPointF(lx + 34, ly),
                                    QPointF(lx + 26, ly - 4),
                                    QPointF(lx + 26, ly + 4)}));
    painter.setPen(QColor("#44506B"));
    painter.drawText(lx + 38, ly - 7, 66, 14, Qt::AlignLeft | Qt::AlignVCenter, "Assigned");
    lx += 104;

    painter.setPen(QPen(QColor("#E8913A"), 1.6, Qt::DashLine));
    painter.drawLine(lx, ly, lx + 34, ly);
    painter.setBrush(QColor("#E8913A"));
    painter.setPen(Qt::NoPen);
    painter.drawPolygon(QPolygonF({QPointF(lx + 34, ly),
                                    QPointF(lx + 26, ly - 4),
                                    QPointF(lx + 26, ly + 4)}));
    painter.setPen(QColor("#44506B"));
    painter.drawText(lx + 38, ly - 7, 68, 14, Qt::AlignLeft | Qt::AlignVCenter, "Request");
    lx += 106;

    painter.setPen(QColor("#D93025"));
    painter.setBrush(QColor("#FFFFFF"));
    painter.drawEllipse(QPoint(lx + 8, ly), 7, 7);
    painter.drawText(lx + 20, ly - 7, 72, 14, Qt::AlignLeft | Qt::AlignVCenter, "Deadlock");

    processNodes_.clear();
    resourceNodes_.clear();

    if (!resources_ || !processIds_) return;
    const auto& resources = resources_->resources();
    const int processCount = static_cast<int>(processIds_->size());
    const int resourceCount = static_cast<int>(resources.size());

    if (processCount == 0 && resourceCount == 0) {
        painter.setFont(QFont("Segoe UI", 11));
        painter.setPen(QColor("#94A3B8"));
        painter.drawText(rect().adjusted(20, 80, -20, -20),
                         Qt::AlignCenter,
                         "Add processes and resources to see the graph.");
        return;
    }

    auto isDeadlockPid = [this](int pid) {
        return std::find(deadlockPids_.begin(), deadlockPids_.end(), pid)
               != deadlockPids_.end();
    };

    const double processY = processCount ? std::max(160.0, height() * 0.34) : 150.0;
    const double resourceY = resourceCount ? height() - 92.0 : 150.0;
    std::vector<QPointF> processPositions(processCount);
    std::vector<QPointF> resourcePositions(resourceCount);

    for (int i = 0; i < processCount; ++i) {
        double x = processCount == 1 ? width() * 0.5
                   : 70.0 + i * (width() - 140.0) / (processCount - 1);
        processPositions[i] = QPointF(x, processY);
    }
    for (int i = 0; i < resourceCount; ++i) {
        double x = resourceCount == 1 ? width() * 0.5
                   : 70.0 + i * (width() - 140.0) / (resourceCount - 1);
        resourcePositions[i] = QPointF(x, resourceY);
    }

    // Draw edges first. Assigned dots are distributed deterministically by process order.
    int edgeCurveIndex = 0;
    for (int r = 0; r < resourceCount; ++r) {
        const auto& resource = resources[r];
        int dotColumns = std::max(1, std::min(6, resource.total));
        int dotRows = std::max(1, (resource.total + dotColumns - 1) / dotColumns);
        int usedWidth = std::max(110, 40 + dotColumns * 20);
        QRectF resourceRect(resourcePositions[r].x() - usedWidth / 2.0,
                            resourcePositions[r].y() - 35.0,
                            usedWidth, 70);

        std::vector<QPointF> dots;
        for (int d = 0; d < resource.total; ++d) {
            int row = d / dotColumns;
            int column = d % dotColumns;
            int rowCount = row == dotRows - 1
                ? resource.total - row * dotColumns
                : dotColumns;
            double startX = resourcePositions[r].x()
                          - (rowCount - 1) * 10.0;
            double x = startX + column * 20.0;
            double y = resourceRect.top() + 43.0 + row * 18.0;
            dots.push_back(QPointF(x, y));
        }

        int nextAllocatedDot = 0;
        for (int i = 0; i < processCount; ++i) {
            int pid = (*processIds_)[i];
            int held = resources_->allocation(pid, r);
            for (int heldIndex = 0; heldIndex < held && nextAllocatedDot < dots.size();
                 ++heldIndex, ++nextAllocatedDot) {
                QPointF dot = dots[nextAllocatedDot];
                QPointF processCenter = processPositions[i];
                QPointF circleStart = circleIntersection(processCenter, 28.0, dot);
                QPointF start = dot;
                QPointF end = circleIntersection(processCenter, 28.0, dot);

                bool red = isDeadlockPid(pid)
                           && std::find(deadlockPids_.begin(), deadlockPids_.end(), pid)
                              != deadlockPids_.end();
                QColor edgeColour = red ? QColor("#D93025") : QColor("#44506B");
                double curve = ((edgeCurveIndex++ % 3) - 1) * 18.0;
                QPointF delta = end - start;
                double length = std::hypot(delta.x(), delta.y());
                QPointF perpendicular(length > 0.001 ? QPointF(-delta.y() / length,
                                                               delta.x() / length)
                                                     : QPointF(0, 1));
                QPointF control1 = start + (end - start) * 0.33 + perpendicular * curve;
                QPointF control2 = start + (end - start) * 0.66 + perpendicular * curve;

                QPainterPath path(start);
                path.cubicTo(control1, control2, end);
                painter.setPen(QPen(edgeColour, red ? 2.4 : 1.6,
                                    Qt::SolidLine, Qt::RoundCap));
                painter.drawPath(path);
                drawArrow(painter, end, control2, edgeColour, true, false);
                circleStart = circleStart;
            }

            int waitingResource = resources_->pendingRes(pid);
            int waitingCount = resources_->pendingCount(pid);
            if (waitingResource == r) {
                QPointF processCenter = processPositions[i];
                QPointF start = circleIntersection(processCenter, 28.0,
                                                   resourcePositions[r]);
                QPointF end = rectIntersection(resourceRect, processCenter,
                                               resourcePositions[r]);
                bool red = isDeadlockPid(pid);
                QColor edgeColour = red ? QColor("#D93025") : QColor("#E8913A");
                QPointF delta = end - start;
                double length = std::hypot(delta.x(), delta.y());
                QPointF perpendicular(length > 0.001 ? QPointF(-delta.y() / length,
                                                               delta.x() / length)
                                                     : QPointF(0, 1));
                double curve = ((edgeCurveIndex++ % 3) - 1) * 18.0;
                QPointF control1 = start + (end - start) * 0.33 + perpendicular * curve;
                QPointF control2 = start + (end - start) * 0.66 + perpendicular * curve;

                QPainterPath path(start);
                path.cubicTo(control1, control2, end);
                painter.setPen(QPen(edgeColour, red ? 2.4 : 1.6,
                                    Qt::DashLine, Qt::RoundCap));
                painter.drawPath(path);
                drawArrow(painter, end, control2, edgeColour, true, true);

                if (waitingCount > 1) {
                    QPointF middle = (start + end) * 0.5;
                    QRectF label(middle.x() - 16, middle.y() - 10, 32, 20);
                    painter.setBrush(QColor("#FFFFFF"));
                    painter.setPen(QPen(QColor("#E2E8F0"), 1));
                    painter.drawRoundedRect(label, 5, 5);
                    painter.setPen(edgeColour);
                    painter.setFont(QFont("Segoe UI", 8, QFont::Bold));
                    painter.drawText(label, Qt::AlignCenter,
                                     QString("x%1").arg(waitingCount));
                }
            }
        }
    }

    // Draw nodes on top of edges.
    for (int i = 0; i < processCount; ++i) {
        int pid = (*processIds_)[i];
        QPointF center = processPositions[i];
        QRectF node(center.x() - 28, center.y() - 28, 56, 56);
        processNodes_.push_back({pid, node});
        QColor processColour = Theme::processColor(pid);
        QColor border = isDeadlockPid(pid) ? QColor("#D93025") : processColour;
        painter.setBrush(QColor("#FFFFFF"));
        painter.setPen(QPen(border, isDeadlockPid(pid) ? 2.4 : 2.0));
        painter.drawEllipse(node);
        painter.setPen(isDeadlockPid(pid) ? QColor("#D93025") : QColor("#1B2540"));
        painter.setFont(QFont("Segoe UI", 10, QFont::Bold));
        painter.drawText(node, Qt::AlignCenter, QString("P%1").arg(pid));
    }

    for (int r = 0; r < resourceCount; ++r) {
        const auto& resource = resources[r];
        int dotColumns = std::max(1, std::min(6, resource.total));
        int dotRows = std::max(1, (resource.total + dotColumns - 1) / dotColumns);
        int usedWidth = std::max(110, 40 + dotColumns * 20);
        QRectF node(resourcePositions[r].x() - usedWidth / 2.0,
                    resourcePositions[r].y() - 35.0,
                    usedWidth, 70);
        resourceNodes_.push_back({r, node});

        painter.setBrush(QColor("#EAF0F7"));
        painter.setPen(QPen(QColor("#1F3A5F"), 2.0));
        painter.drawRoundedRect(node, 7, 7);
        painter.setPen(QColor("#1B2540"));
        painter.setFont(QFont("Segoe UI", 9, QFont::DemiBold));
        painter.drawText(QRectF(node.left() + 5, node.top() + 5,
                                node.width() - 10, 16),
                         Qt::AlignCenter,
                         QString::fromStdString(resource.name));

        int allocatedCount = resource.total - resource.available;
        int availableCount = resource.available;
        int allocatedRemaining = allocatedCount;
        for (int d = 0; d < resource.total; ++d) {
            int row = d / dotColumns;
            int column = d % dotColumns;
            int rowCount = row == dotRows - 1
                ? resource.total - row * dotColumns
                : dotColumns;
            double startX = resourcePositions[r].x() - (rowCount - 1) * 10.0;
            double x = startX + column * 20.0;
            double y = node.top() + 43.0 + row * 18.0;
            bool allocated = allocatedRemaining-- > 0;
            painter.setBrush(allocated ? QColor("#44506B") : QColor("#FFFFFF"));
            painter.setPen(QPen(QColor("#44506B"), 1.2));
            painter.drawEllipse(QPointF(x, y), 5.0, 5.0);
        }
        availableCount = availableCount;
    }
}
