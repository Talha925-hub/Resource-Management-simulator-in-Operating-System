#include "MonitorPage.h"

#include "CodePanel.h"
#include "MonitorView.h"
#include "VariablePanel.h"

#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

namespace syncsim {
namespace {

QGroupBox* card(const QString& title, QVBoxLayout*& layout) {
    auto* box = new QGroupBox(title);
    layout = new QVBoxLayout(box);
    layout->setContentsMargins(10, 12, 10, 10);
    return box;
}

QScrollArea* scrollFor(QWidget* child) {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(child);
    return scroll;
}

} // namespace

MonitorPage::MonitorPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(9);

    auto* controlsBox = new QGroupBox("Monitor Simulation Controls");
    auto* controls = new QVBoxLayout(controlsBox);
    auto* row = new QHBoxLayout;
    interleavingCombo_ = new QComboBox;
    interleavingCombo_->addItems({"Manual", "Round Robin", "Random"});
    seedSpin_ = new QSpinBox;
    seedSpin_->setRange(0, 2147483647);
    seedSpin_->setValue(1);
    row->addWidget(new QLabel("Interleaving"));
    row->addWidget(interleavingCombo_);
    row->addWidget(new QLabel("Seed"));
    row->addWidget(seedSpin_);
    auto* autoStep = new QPushButton("Auto Step");
    auto* play = new QPushButton("Play");
    auto* pause = new QPushButton("Pause");
    auto* reset = new QPushButton("Reset");
    row->addWidget(autoStep);
    row->addWidget(play);
    row->addWidget(pause);
    row->addWidget(reset);
    row->addStretch();
    row->addWidget(new QLabel("Speed"));
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(0, 5);
    speedSlider_->setValue(1);
    speedSlider_->setTickPosition(QSlider::TicksBelow);
    speedSlider_->setTickInterval(1);
    speedSlider_->setMaximumWidth(145);
    speedLabel_ = new QLabel("1x");
    speedLabel_->setMinimumWidth(42);
    row->addWidget(speedSlider_);
    row->addWidget(speedLabel_);
    controls->addLayout(row);
    root->addWidget(controlsBox);

    statusBanner_ = new QLabel;
    statusBanner_->setAlignment(Qt::AlignCenter);
    statusBanner_->setMinimumHeight(36);
    statusBanner_->setStyleSheet("border-radius:8px;padding:7px;font-weight:700;");
    root->addWidget(statusBanner_);

    auto* content = new QWidget;
    auto* columns = new QHBoxLayout(content);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(9);
    QVBoxLayout* codeBoxLayout = nullptr;
    auto* codeBox = card("Process Code", codeBoxLayout);
    auto* codeContents = new QWidget;
    codeLayout_ = new QVBoxLayout(codeContents);
    codeLayout_->setContentsMargins(0, 0, 0, 0);
    codeLayout_->setSpacing(6);
    for (int pid = 1; pid <= engine_.processCount(); ++pid) {
        auto* panel = new CodePanel;
        panel->setMinimumWidth(245);
        auto* button = new QPushButton(QString("Step P%1").arg(pid));
        codePanels_.push_back(panel);
        processButtons_.push_back(button);
        codeLayout_->addWidget(panel);
        codeLayout_->addWidget(button, 0, Qt::AlignRight);
        connect(button, &QPushButton::clicked, this,
                [this, pid] { stepProcess(pid); });
    }
    codeLayout_->addStretch();
    codeBoxLayout->addWidget(scrollFor(codeContents));
    columns->addWidget(codeBox, 3);

    QVBoxLayout* graphicBoxLayout = nullptr;
    auto* graphicBox = card("Bounded-Buffer Monitor", graphicBoxLayout);
    monitorView_ = new MonitorView;
    graphicBoxLayout->addWidget(monitorView_, 1);
    auto* procedureCode = new QLabel(
        "Producer: enter; while full wait(notFull); insert; "
        "signal(notEmpty); exit.\n"
        "Consumer: enter; while empty wait(notEmpty); remove; "
        "signal(notFull); exit.");
    procedureCode->setWordWrap(true);
    procedureCode->setStyleSheet("background:#1d2b40;color:#dbe7f5;"
                                 "border-radius:7px;padding:9px;");
    graphicBoxLayout->addWidget(procedureCode);
    columns->addWidget(graphicBox, 3);

    auto* side = new QWidget;
    auto* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    QVBoxLayout* variableBoxLayout = nullptr;
    auto* variableBox = card("Shared Variables", variableBoxLayout);
    variables_ = new VariablePanel;
    variableBoxLayout->addWidget(variables_);
    sideLayout->addWidget(variableBox);
    QVBoxLayout* queueBoxLayout = nullptr;
    auto* queueBox = card("Queues", queueBoxLayout);
    queueList_ = new QListWidget;
    queueList_->setMinimumHeight(95);
    queueBoxLayout->addWidget(queueList_);
    sideLayout->addWidget(queueBox);
    QVBoxLayout* logBoxLayout = nullptr;
    auto* logBox = card("Event Log", logBoxLayout);
    eventLog_ = new QListWidget;
    eventLog_->setMinimumHeight(120);
    eventLog_->setStyleSheet("background:#0f172a;color:#e2e8f0;border:0;"
                             "border-radius:7px;padding:5px;");
    logBoxLayout->addWidget(eventLog_);
    sideLayout->addWidget(logBox, 1);
    side->setMinimumWidth(270);
    columns->addWidget(side, 3);
    root->addWidget(scrollFor(content), 1);

    auto* observeBox = new QGroupBox("What to observe");
    observeBox->setCheckable(true);
    observeBox->setChecked(false);
    auto* observeLayout = new QVBoxLayout(observeBox);
    auto* observe = new QLabel(
        "• Only one process owns the monitor at a time.\n"
        "• wait(condition) releases the monitor and queues the caller.\n"
        "• signal(condition) moves one waiter to the FIFO entry queue.\n"
        "• The signaled process rechecks the while-condition after reacquiring.");
    observe->setWordWrap(true);
    observeLayout->addWidget(observe);
    observe->setVisible(false);
    connect(observeBox, &QGroupBox::toggled, observe, &QLabel::setVisible);
    root->addWidget(observeBox);

    timer_ = new QTimer(this);
    variableFlashTimer_ = new QTimer(this);
    variableFlashTimer_->setSingleShot(true);
    connect(timer_, &QTimer::timeout, this, [this] {
        if (!stepAutomatically()) timer_->stop();
    });
    connect(variableFlashTimer_, &QTimer::timeout, this, [this] {
        variables_->setVariables(engine_.variables(), false);
        flashVariables_.clear();
    });
    connect(autoStep, &QPushButton::clicked, this, [this] { stepAutomatically(); });
    connect(play, &QPushButton::clicked, this, [this] {
        if (interleavingCombo_->currentIndex() != 0) {
            setPlaybackInterval();
            timer_->start();
        }
    });
    connect(pause, &QPushButton::clicked, timer_, &QTimer::stop);
    connect(reset, &QPushButton::clicked, this, [this] { resetSimulation(); });
    connect(interleavingCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [autoStep, play](int index) {
                autoStep->setEnabled(index != 0);
                play->setEnabled(index != 0);
            });
    connect(speedSlider_, &QSlider::valueChanged, this, [this](int index) {
        static const double speeds[] = {0.5, 1.0, 1.5, 2.0, 3.0, 4.0};
        static const char* labels[] = {"0.5x", "1x", "1.5x", "2x", "3x", "4x"};
        speed_ = speeds[index];
        speedLabel_->setText(labels[index]);
        setPlaybackInterval();
    });
    resetSimulation();
}

} // namespace syncsim
