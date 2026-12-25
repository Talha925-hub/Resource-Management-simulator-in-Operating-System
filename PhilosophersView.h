#pragma once

#include "core/sync/DiningPhilosophers.h"

#include <QWidget>

namespace syncsim {

class PhilosophersView final : public QWidget {
public:
    explicit PhilosophersView(QWidget* parent = nullptr);
    void setEngine(const DiningPhilosophersEngine* engine);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const DiningPhilosophersEngine* engine_ = nullptr;
};

} // namespace syncsim
