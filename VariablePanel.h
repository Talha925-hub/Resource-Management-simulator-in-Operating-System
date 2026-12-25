#pragma once

#include "core/sync/SyncTypes.h"

#include <QWidget>

class QTableWidget;

namespace syncsim {

class VariablePanel final : public QWidget {
public:
    explicit VariablePanel(QWidget* parent = nullptr);
    void setVariables(const std::vector<SyncVariable>& variables,
                      bool showTransientHighlight = true);

private:
    QTableWidget* table_ = nullptr;
};

} // namespace syncsim
