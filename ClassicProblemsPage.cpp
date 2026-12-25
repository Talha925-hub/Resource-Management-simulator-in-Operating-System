#include "ClassicProblemsPage.h"

#include "BufferView.h"
#include "CodePanel.h"
#include "DatabaseView.h"
#include "PhilosophersView.h"
#include "VariablePanel.h"

#include "core/DeadlockDetector.h"
#include "core/ResourceManager.h"

#include <QComboBox>
#include <QGraphicsDropShadowEffect>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace syncsim {
namespace {

QGroupBox* card(const QString& title, QVBoxLayout*& layout) {
    auto* box = new QGroupBox(title);
    auto* shadow = new QGraphicsDropShadowEffect(box);
    shadow->setBlurRadius(16);
    shadow->setOffset(0, 3);
    shadow->setColor(QColor(30, 41, 59, 28));
    box->setGraphicsEffect(shadow);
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

ClassicProblemsPage::ClassicProblemsPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(9);

    auto* selectBox = new QGroupBox("Classic Synchronization Problem");
    auto* selectLayout = new QHBoxLayout(selectBox);
    scenarioCombo_ = new QComboBox;
    scenarioCombo_->addItems({"Producer-Consumer", "Readers-Writers",
                              "Dining Philosophers"});
    modeCombo_ = new QComboBox;
    selectLayout->addWidget(new QLabel("Scenario"));
    selectLayout->addWidget(scenarioCombo_, 2);
    selectLayout->addWidget(new QLabel("Mode"));
    selectLayout->addWidget(modeCombo_, 2);
    detectorButton_ = new QPushButton("Run Deadlock Detector");
    selectLayout->addWidget(detectorButton_);
    root->addWidget(selectBox);

    auto* controlsBox = new QGroupBox("Step Controls");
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
    codeContainer_ = new QWidget;
    codeLayout_ = new QVBoxLayout(codeContainer_);
    codeLayout_->setContentsMargins(0, 0, 0, 0);
    codeLayout_->setSpacing(7);
    codeBoxLayout->addWidget(scrollFor(codeContainer_));
    columns->addWidget(codeBox, 3);

    QVBoxLayout* graphicBoxLayout = nullptr;
    auto* graphicBox = card("Scenario Graphic", graphicBoxLayout);
    graphicStack_ = new QStackedWidget;
    bufferView_ = new BufferView;
    databaseView_ = new DatabaseView;
    philosophersView_ = new PhilosophersView;
    graphicStack_->addWidget(bufferView_);
    graphicStack_->addWidget(databaseView_);
    graphicStack_->addWidget(philosophersView_);
    graphicBoxLayout->addWidget(graphicStack_, 1);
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
    queueList_->setMinimumHeight(90);
    queueBoxLayout->addWidget(queueList_);
    sideLayout->addWidget(queueBox);
    QVBoxLayout* logBoxLayout = nullptr;
    auto* logBox = card("Event Log", logBoxLayout);
    eventLog_ = new QListWidget;
    eventLog_->setMinimumHeight(130);
    eventLog_->setStyleSheet("background:#0f172a;color:#e2e8f0;border:0;"
                             "border-radius:7px;padding:5px;");
    logBoxLayout->addWidget(eventLog_);
    sideLayout->addWidget(logBox, 1);
    detectorResult_ = new QLabel;
    detectorResult_->setWordWrap(true);
    sideLayout->addWidget(detectorResult_);
    side->setMinimumWidth(270);
    columns->addWidget(side, 3);
    root->addWidget(scrollFor(content), 1);

    auto* observeBox = new QGroupBox("What to observe");
    observeBox->setCheckable(true);
    observeBox->setChecked(false);
    auto* observeLayout = new QVBoxLayout(observeBox);
    observeLabel_ = new QLabel;
    observeLabel_->setWordWrap(true);
    observeLayout->addWidget(observeLabel_);
    observeLabel_->setVisible(false);
    connect(observeBox, &QGroupBox::toggled, observeLabel_, &QLabel::setVisible);
    root->addWidget(observeBox);

    timer_ = new QTimer(this);
    variableFlashTimer_ = new QTimer(this);
    variableFlashTimer_->setSingleShot(true);
    connect(timer_, &QTimer::timeout, this, [this] {
        if (!stepAutomatically()) timer_->stop();
    });
    connect(variableFlashTimer_, &QTimer::timeout, this, [this] {
        variables_->setVariables(currentEngine()->variables(), false);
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
    connect(detectorButton_, &QPushButton::clicked,
            this, [this] { runDeadlockDetector(); });
    connect(scenarioCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this] { configureModes(); resetSimulation(); });
    connect(modeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this] { resetSimulation(); });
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

    configureModes();
    resetSimulation();
}

SyncEngine* ClassicProblemsPage::currentEngine() {
    if (scenarioCombo_->currentIndex() == 0) return &producer_;
    if (scenarioCombo_->currentIndex() == 1) return &readers_;
    return &dining_;
}

void ClassicProblemsPage::configureModes() {
    const QSignalBlocker blocker(modeCombo_);
    modeCombo_->clear();
    if (scenarioCombo_->currentIndex() == 0) {
        modeCombo_->addItems({"Synchronized", "Unsafe (no semaphores)"});
        modeCombo_->setEnabled(true);
    } else if (scenarioCombo_->currentIndex() == 1) {
        modeCombo_->addItem("First readers-writers problem");
        modeCombo_->setEnabled(false);
    } else {
        modeCombo_->addItems({"Naive (pick left then right)",
                              "Fixed (at most 4 philosophers)"});
        modeCombo_->setEnabled(true);
    }
    detectorButton_->setEnabled(scenarioCombo_->currentIndex() == 2);
    if (scenarioCombo_->currentIndex() == 0) {
        observeLabel_->setText(
            "• Producers append items; consumers remove from the front.\n"
            "• empty and full count available slots and items.\n"
            "• The mutex protects buffer updates.\n"
            "• Unsafe mode makes overflow and underflow visible.");
    } else if (scenarioCombo_->currentIndex() == 1) {
        observeLabel_->setText(
            "• Multiple readers may access the database together.\n"
            "• The first reader acquires wrt; the last releases it.\n"
            "• Writers hold wrt for exclusive access.\n"
            "• Compare active readers with the writer state.");
    } else {
        observeLabel_->setText(
            "• Each philosopher needs both adjacent chopsticks to eat.\n"
            "• Naive ordering can leave every process waiting.\n"
            "• The fixed solution admits at most four philosophers.\n"
            "• Run the existing detector against the current holds and waits.");
    }
    graphicStack_->setCurrentIndex(scenarioCombo_->currentIndex());
    detectorResult_->clear();
}

void ClassicProblemsPage::resetSimulation() {
    timer_->stop();
    variableFlashTimer_->stop();
    flashVariables_.clear();
    lastPid_ = 0;
    random_.seed(static_cast<quint32>(seedSpin_->value()));
    if (scenarioCombo_->currentIndex() == 0) {
        producer_.reset(modeCombo_->currentIndex() == 0
                            ? BufferMode::Synchronized : BufferMode::Unsafe);
    } else if (scenarioCombo_->currentIndex() == 1) {
        readers_.reset();
    } else {
        dining_.reset(modeCombo_->currentIndex() == 0
                          ? DiningMode::Naive : DiningMode::Fixed);
    }
    eventLog_->clear();
    detectorResult_->clear();
    rebuildCodePanels();
    refresh();
    appendEvent("Simulation reset.");
}

void ClassicProblemsPage::rebuildCodePanels() {
    while (QLayoutItem* item = codeLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    codePanels_.clear();
    processButtons_.clear();
    SyncEngine* engine = currentEngine();
    for (int pid = 1; pid <= engine->processCount(); ++pid) {
        auto* panel = new CodePanel;
        panel->setMinimumWidth(250);
        auto* button = new QPushButton(QString("Step P%1").arg(pid));
        connect(button, &QPushButton::clicked, this,
                [this, pid] { stepProcess(pid); });
        codePanels_.push_back(panel);
        processButtons_.push_back(button);
        codeLayout_->addWidget(panel);
        codeLayout_->addWidget(button, 0, Qt::AlignRight);
    }
    codeLayout_->addStretch();
}

} // namespace syncsim
