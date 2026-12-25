#include "SyncSimulationPage.h"

#include "CodePanel.h"
#include "CriticalSectionView.h"
#include "VariablePanel.h"

#include <QComboBox>
#include <QGraphicsDropShadowEffect>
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

QScrollArea* scrollFor(QWidget* child) {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(child);
    return scroll;
}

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

} // namespace

SyncSimulationPage::SyncSimulationPage(Kind kind, QWidget* parent)
    : QWidget(parent), kind_(kind) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(10);

    auto* controlsBox = new QGroupBox("Simulation Controls");
    auto* controls = new QVBoxLayout(controlsBox);
    auto* topRow = new QHBoxLayout;
    modeCombo_ = new QComboBox;
    if (kind_ == Kind::Race) {
        modeCombo_->addItems({"None (no protection)", "Peterson",
                              "Test-and-Set", "Compare-and-Swap",
                              "Semaphore mutex"});
        topRow->addWidget(new QLabel("Protection"));
        topRow->addWidget(modeCombo_, 2);
    } else if (kind_ == Kind::Hardware) {
        modeCombo_->addItems({"Test-and-Set", "Compare-and-Swap"});
        topRow->addWidget(new QLabel("Atomic lock"));
        topRow->addWidget(modeCombo_, 2);
    }

    semaphoreSpin_ = new QSpinBox;
    semaphoreSpin_->setRange(1, 3);
    semaphoreSpin_->setValue(1);
    if (kind_ == Kind::Semaphore) {
        topRow->addWidget(new QLabel("Initial S (1 = binary)"));
        topRow->addWidget(semaphoreSpin_);
    }
    interleavingCombo_ = new QComboBox;
    interleavingCombo_->addItems({"Manual", "Round Robin", "Random"});
    seedSpin_ = new QSpinBox;
    seedSpin_->setRange(0, 2147483647);
    seedSpin_->setValue(1);
    topRow->addWidget(new QLabel("Interleaving"));
    topRow->addWidget(interleavingCombo_);
    topRow->addWidget(new QLabel("Seed"));
    topRow->addWidget(seedSpin_);
    controls->addLayout(topRow);

    auto* buttonRow = new QHBoxLayout;
    auto* autoStep = new QPushButton("Auto Step");
    auto* play = new QPushButton("Play");
    auto* pause = new QPushButton("Pause");
    auto* reset = new QPushButton("Reset");
    buttonRow->addWidget(autoStep);
    buttonRow->addWidget(play);
    buttonRow->addWidget(pause);
    buttonRow->addWidget(reset);
    if (kind_ == Kind::Race) {
        auto* demonstrate = new QPushButton("Demonstrate lost update");
        buttonRow->addWidget(demonstrate);
        connect(demonstrate, &QPushButton::clicked,
                this, &SyncSimulationPage::runLostUpdateScript);
    }
    buttonRow->addStretch();
    buttonRow->addWidget(new QLabel("Speed"));
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(0, 5);
    speedSlider_->setValue(1);
    speedSlider_->setTickPosition(QSlider::TicksBelow);
    speedSlider_->setTickInterval(1);
    speedSlider_->setMaximumWidth(150);
    speedLabel_ = new QLabel("1x");
    speedLabel_->setMinimumWidth(42);
    buttonRow->addWidget(speedSlider_);
    buttonRow->addWidget(speedLabel_);
    controls->addLayout(buttonRow);
    root->addWidget(controlsBox);

    statusBanner_ = new QLabel;
    statusBanner_->setAlignment(Qt::AlignCenter);
    statusBanner_->setMinimumHeight(38);
    statusBanner_->setStyleSheet("border-radius:8px;padding:8px;font-weight:700;");
    root->addWidget(statusBanner_);

    auto* content = new QWidget;
    auto* columns = new QHBoxLayout(content);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(10);

    QVBoxLayout* codeLayout = nullptr;
    auto* codeBox = card("Process Code", codeLayout);
    const int count = kind_ == Kind::Semaphore ? 3 : 2;
    for (int pid = 1; pid <= count; ++pid) {
        auto* processBlock = new QWidget;
        auto* processBlockLayout = new QVBoxLayout(processBlock);
        processBlockLayout->setContentsMargins(0, 0, 0, 0);
        processBlockLayout->setSpacing(5);
        auto* panel = new CodePanel;
        panel->setMinimumWidth(245);
        codePanels_.push_back(panel);
        auto* stepButton = new QPushButton(QString("Step P%1").arg(pid));
        processButtons_.push_back(stepButton);
        connect(stepButton, &QPushButton::clicked, this,
                [this, pid] { stepProcess(pid); });
        processBlockLayout->addWidget(panel);
        processBlockLayout->addWidget(stepButton, 0, Qt::AlignRight);
        codeLayout->addWidget(processBlock);
    }
    auto* codeScroll = scrollFor(codeBox);
    codeScroll->setMinimumWidth(275);
    columns->addWidget(codeScroll, 3);

    QVBoxLayout* graphicLayout = nullptr;
    auto* graphicBox = card("Critical-Section Graphic", graphicLayout);
    graphic_ = new CriticalSectionView;
    graphicLayout->addWidget(graphic_, 1);
    auto* details = new QLabel;
    details->setWordWrap(true);
    details->setStyleSheet("color:#cbd5e1;padding:5px;");
    if (kind_ == Kind::Hardware) {
        details->setText("Atomic instruction: test-and-set / compare-and-swap is "
                         "executed as one indivisible step. These simple spin-lock "
                         "versions do not guarantee bounded waiting; starvation is possible.");
    } else if (kind_ == Kind::Semaphore) {
        details->setText("Busy waiting (Peterson and spin locks) repeatedly checks a "
                         "condition. A blocking semaphore places a process in a FIFO "
                         "queue until signal wakes it.");
    } else {
        details->setText("The shared counter is incremented by each process. The "
                         "critical section protects the read-modify-write sequence.");
    }
    graphicLayout->addWidget(details);
    if (kind_ == Kind::Race) {
        requirementsLabel_ = new QLabel;
        requirementsLabel_->setWordWrap(true);
        requirementsLabel_->setStyleSheet("background:#1d2b40;border-radius:7px;"
                                          "padding:8px;color:#dbe7f5;");
        graphicLayout->addWidget(requirementsLabel_);
    }
    columns->addWidget(graphicBox, 3);

    auto* sideColumn = new QWidget;
    auto* sideLayout = new QVBoxLayout(sideColumn);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(8);
    QVBoxLayout* variableLayout = nullptr;
    auto* variableBox = card("Shared Variables", variableLayout);
    variables_ = new VariablePanel;
    variableLayout->addWidget(variables_);
    sideLayout->addWidget(variableBox);

    QVBoxLayout* queueLayout = nullptr;
    auto* queueBox = card("Queues", queueLayout);
    queueList_ = new QListWidget;
    queueList_->setMinimumHeight(72);
    queueLayout->addWidget(queueList_);
    sideLayout->addWidget(queueBox);

    QVBoxLayout* logLayout = nullptr;
    auto* logBox = card("Event Log", logLayout);
    eventLog_ = new QListWidget;
    eventLog_->setMinimumHeight(125);
    eventLog_->setStyleSheet("background:#0f172a;color:#e2e8f0;border:0;"
                             "border-radius:7px;padding:5px;");
    logLayout->addWidget(eventLog_);
    sideLayout->addWidget(logBox, 1);
    sideColumn->setMinimumWidth(270);
    columns->addWidget(sideColumn, 3);

    auto* observeBox = new QGroupBox("What to observe");
    observeBox->setCheckable(true);
    observeBox->setChecked(false);
    auto* observeLayout = new QVBoxLayout(observeBox);
    observeLabel_ = new QLabel;
    observeLabel_->setWordWrap(true);
    if (kind_ == Kind::Race) {
        observeLabel_->setText("• The three counter operations are separate steps.\n"
                               "• Interleaving reads and writes can lose an update.\n"
                               "• Protection prevents simultaneous critical-section entry.\n"
                               "• Compare final counter values across protection modes.");
    } else if (kind_ == Kind::Peterson) {
        observeLabel_->setText("• Each process announces intent with its flag.\n"
                               "• turn breaks ties when both processes request entry.\n"
                               "• A true while condition keeps the PC at that line.\n"
                               "• Inspect both flags, turn, and per-process spin counts.");
    } else if (kind_ == Kind::Hardware) {
        observeLabel_->setText("• Each atomic instruction checks and sets the lock in one step.\n"
                               "• A failed attempt leaves the process on the loop line.\n"
                               "• Observe mutual exclusion and spin-step counts.\n"
                               "• Simple spin locks may starve a waiting process.");
    } else {
        observeLabel_->setText("• wait consumes a permit or blocks the process.\n"
                               "• Blocked processes are shown in FIFO order.\n"
                               "• signal hands a permit to the queue's first process.\n"
                               "• The semaphore count never becomes negative.");
    }
    observeLayout->addWidget(observeLabel_);
    observeLabel_->setVisible(false);
    connect(observeBox, &QGroupBox::toggled, observeLabel_, &QLabel::setVisible);

    auto* pageContents = new QWidget;
    auto* pageLayout = new QVBoxLayout(pageContents);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->addWidget(content);
    pageLayout->addWidget(observeBox);
    root->addWidget(pageContents, 1);

    timer_ = new QTimer(this);
    variableFlashTimer_ = new QTimer(this);
    variableFlashTimer_->setSingleShot(true);
    connect(timer_, &QTimer::timeout, this, [this] {
        if (!script_.empty()) {
            if (scriptIndex_ >= script_.size()) {
                timer_->stop();
                script_.clear();
                return;
            }
            const int pid = script_[scriptIndex_++];
            if (engine_.isRunnable(pid)) {
                stepProcess(pid);
            } else {
                timer_->stop();
                script_.clear();
            }
            if (scriptIndex_ >= script_.size()) {
                timer_->stop();
                script_.clear();
            }
            return;
        }
        if (!stepAutomatically()) {
            timer_->stop();
        }
    });
    connect(variableFlashTimer_, &QTimer::timeout, this, [this] {
        variables_->setVariables(engine_.variables(), false);
    });

    connect(autoStep, &QPushButton::clicked, this, [this] { stepAutomatically(); });
    connect(play, &QPushButton::clicked, this, [this] {
        if (interleavingCombo_->currentIndex() != 0) {
            setPlaybackInterval();
            timer_->start();
        }
    });
    connect(pause, &QPushButton::clicked, timer_, &QTimer::stop);
    connect(reset, &QPushButton::clicked, this, &SyncSimulationPage::resetSimulation);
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
    if (modeCombo_->count() > 0) {
        connect(modeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this] { resetSimulation(); });
    }
    connect(semaphoreSpin_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this] {
                if (kind_ == Kind::Semaphore) {
                    resetSimulation();
                }
            });

    resetSimulation();
}

} // namespace syncsim
