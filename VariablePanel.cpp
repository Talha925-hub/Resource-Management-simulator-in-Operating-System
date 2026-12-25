#include "VariablePanel.h"

#include <QHeaderView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace syncsim {

VariablePanel::VariablePanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    table_ = new QTableWidget;
    table_->setColumnCount(2);
    table_->setHorizontalHeaderLabels({"Variable", "Value"});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->setMinimumHeight(115);
    layout->addWidget(table_);
}

void VariablePanel::setVariables(const std::vector<SyncVariable>& variables,
                                 bool showTransientHighlight) {
    table_->setRowCount(static_cast<int>(variables.size()));
    for (int row = 0; row < static_cast<int>(variables.size()); ++row) {
        const SyncVariable& variable = variables[static_cast<std::size_t>(row)];
        auto* name = new QTableWidgetItem(QString::fromStdString(variable.name));
        auto* value = new QTableWidgetItem(QString::fromStdString(variable.value));
        if (showTransientHighlight && variable.changed) {
            name->setBackground(QColor("#fef3c7"));
            value->setBackground(QColor("#fef3c7"));
        }
        table_->setItem(row, 0, name);
        table_->setItem(row, 1, value);
    }
}

} // namespace syncsim
