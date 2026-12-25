#pragma once

#include "core/sync/Monitor.h"

#include <QWidget>

namespace syncsim {

class MonitorView final : public QWidget {
public:
    explicit MonitorView(QWidget* parent = nullptr);
    void setEngine(const MonitorEngine* engine);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const MonitorEngine* engine_ = nullptr;
};

} // namespace syncsim
