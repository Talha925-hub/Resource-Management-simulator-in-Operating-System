#include "CodePanel.h"

#include "ui/Theme.h"

#include <algorithm>
#include <QLabel>
#include <QVBoxLayout>

namespace syncsim {

CodePanel::CodePanel(QWidget* parent) : QWidget(parent) {
    setObjectName("syncCodePanel");
    setStyleSheet("#syncCodePanel { background:#172338;border:1px solid #2b3b54;"
                  "border-radius:10px; }");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 9, 10, 10);
    layout->setSpacing(5);
    name_ = new QLabel;
    name_->setStyleSheet("font-weight:700;font-size:14px;");
    state_ = new QLabel;
    state_->setAlignment(Qt::AlignCenter);
    state_->setMaximumWidth(105);
    spin_ = new QLabel;
    spin_->setStyleSheet("color:#9cadc5;font-size:11px;");
    linesLayout_ = new QVBoxLayout;
    linesLayout_->setSpacing(3);
    layout->addWidget(name_);
    layout->addWidget(state_, 0, Qt::AlignLeft);
    layout->addWidget(spin_);
    layout->addLayout(linesLayout_);
    layout->addStretch();
}

void CodePanel::setProcess(const SyncProcess& process) {
    const QColor color = Theme::processColor(process.pid);
    name_->setText(QString::fromStdString(process.name));
    name_->setStyleSheet(QString("font-weight:700;font-size:14px;color:%1;")
                             .arg(color.name()));
    QString stateText;
    QString stateColor;
    switch (process.state) {
    case PState::Ready: stateText = "Ready"; stateColor = "#fcd34d"; break;
    case PState::Running: stateText = "Running"; stateColor = "#86efac"; break;
    case PState::Waiting: stateText = "Waiting"; stateColor = "#fdba74"; break;
    case PState::Terminated: stateText = "Terminated"; stateColor = "#93c5fd"; break;
    }
    state_->setText(stateText);
    state_->setStyleSheet(QString("background:#26364d;color:%1;border-radius:8px;"
                                  "padding:4px 8px;font-size:11px;font-weight:700;")
                              .arg(stateColor));
    spin_->setText(QString("PC: %1    Spin steps: %2")
                       .arg(process.pc).arg(process.spinSteps));

    while (!lines_.empty()) {
        QLabel* line = lines_.back();
        lines_.pop_back();
        linesLayout_->removeWidget(line);
        delete line;
    }
    for (int index = 0; index < static_cast<int>(process.code.size()); ++index) {
        const bool critical = std::find(process.criticalLines.begin(),
                                        process.criticalLines.end(), index) !=
                              process.criticalLines.end();
        const bool current = process.pc == index &&
                             process.state != PState::Terminated;
        auto* line = new QLabel(
            QString("%1 %2").arg(current ? "▶" : " ",
                                 QString::fromStdString(
                                     process.code[static_cast<std::size_t>(index)])));
        line->setWordWrap(true);
        line->setStyleSheet(QString("padding:5px;border-radius:5px;"
                                    "background:%1;color:%2;font-family:Consolas;")
                                .arg(current ? "#1e3a5f"
                                 : critical ? "#3b2b1d" : "#1d2b40")
                                .arg(current ? "#bfdbfe"
                                 : critical ? "#fed7aa" : "#dbe7f5"));
        linesLayout_->addWidget(line);
        lines_.push_back(line);
    }
}

} // namespace syncsim
