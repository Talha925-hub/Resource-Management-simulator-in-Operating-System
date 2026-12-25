#pragma once

#include "core/sync/SyncTypes.h"

#include <QWidget>
#include <vector>

class QLabel;
class QVBoxLayout;

namespace syncsim {

class CodePanel final : public QWidget {
public:
    explicit CodePanel(QWidget* parent = nullptr);
    void setProcess(const SyncProcess& process);

private:
    QLabel* name_ = nullptr;
    QLabel* state_ = nullptr;
    QLabel* spin_ = nullptr;
    QVBoxLayout* linesLayout_ = nullptr;
    std::vector<QLabel*> lines_;
};

} // namespace syncsim
