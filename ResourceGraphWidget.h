#pragma once

#include "core/ResourceManager.h"
#include <QRectF>
#include <QWidget>
#include <vector>

class QVariantAnimation;
class QMouseEvent;

class ResourceGraphWidget : public QWidget {
    Q_OBJECT
public:
    explicit ResourceGraphWidget(QWidget* parent = nullptr);
    void setModel(const ResourceManager* resources, const std::vector<int>* processIds);
    void setDeadlockPids(const std::vector<int>& pids);

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    const ResourceManager* resources_ = nullptr;
    const std::vector<int>* processIds_ = nullptr;
    std::vector<int> deadlockPids_;
    QVariantAnimation* pulse_ = nullptr;
    int pulseValue_ = 0;

    std::vector<std::pair<int, QRectF>> processNodes_;
    std::vector<std::pair<int, QRectF>> resourceNodes_;
};
