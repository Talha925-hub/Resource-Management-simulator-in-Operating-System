#pragma once

#include "core/sync/SyncTypes.h"

#include <QWidget>
#include <vector>

namespace syncsim {

class CriticalSectionView final : public QWidget {
public:
    explicit CriticalSectionView(QWidget* parent = nullptr);
    void setProcesses(const std::vector<SyncProcess>& processes, bool violation);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<SyncProcess> processes_;
    bool violation_ = false;
};

} // namespace syncsim
