#include "MainWindow.h"
#include "Theme.h"
#include "ui/sync/SyncTab.h"
#include "core/DeadlockDetector.h"
#include "core/Validation.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {
QTableWidgetItem* centeredItem(const QString& text) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(Qt::AlignCenter);
    item->setForeground(QColor("#E2E8F0"));
    return item;
}

void addCardShadow(QWidget* widget) {
    auto* shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(18);
    shadow->setOffset(0, 3);
    shadow->setColor(QColor(30, 41, 59, 32));
    widget->setGraphicsEffect(shadow);
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("OS Resource Management Simulator");
    resize(1280, 820);
    setMinimumSize(1100, 700);
    setStyleSheet(Theme::StyleSheet);
    statusBar()->setStyleSheet("QStatusBar { background:#111c2f; color:#cbd5e1;"
                               "border-top:1px solid #2b3b54; padding:4px 12px; }");
    statusBar()->showMessage("Ready - add a process to begin");

    playbackTimer_ = new QTimer(this);
    playbackTimer_->setInterval(500);
    connect(playbackTimer_, &QTimer::timeout, this, &MainWindow::updateSimulationClock);

    auto* tabs = new QTabWidget(this);
    tabs->setDocumentMode(true);

    auto* banner = new QFrame;
    banner->setObjectName("banner");
    banner->setFixedHeight(96);
    banner->setStyleSheet("#banner { background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
                          "stop:0 #0f172a,stop:.72 #172554,stop:1 #1e3a8a);"
                          "border-radius:12px;border:1px solid #263b66; }"
                          "#bannerTitle { color:white;font-size:23px;font-weight:700; }"
                          "#bannerSubtitle { color:#bfdbfe;font-size:12px; }");
    auto* bannerLayout = new QHBoxLayout(banner);
    bannerLayout->setContentsMargins(22, 8, 18, 8);
    bannerLayout->setSpacing(14);
    auto* bannerText = new QVBoxLayout;
    auto* title = new QLabel("OS RESOURCE LAB");
    title->setObjectName("bannerTitle");
    auto* subtitle = new QLabel("CPU scheduling, resource allocation and deadlock analysis.");
    subtitle->setObjectName("bannerSubtitle");
    bannerText->addWidget(title);
    bannerText->addWidget(subtitle);
    bannerLayout->addLayout(bannerText);
    bannerLayout->addStretch();

    auto* pipeline = new QHBoxLayout;
    pipeline->setSpacing(7);
    const QStringList labels{"SCHEDULER", "CPU", "RESOURCES", "DEADLOCK"};
    for (int i = 0; i < labels.size(); ++i) {
        auto* chip = new QLabel(labels[i]);
        chip->setAlignment(Qt::AlignCenter);
        chip->setMinimumWidth(i == 3 ? 90 : 74);
        chip->setMaximumWidth(110);
        chip->setStyleSheet(QString("background:%1;color:white;border-radius:7px;"
                                    "padding:10px 8px;font-size:8px;font-weight:700;")
                                    .arg(i == 0 ? "#334155" : i == 1 ? "#1d4ed8"
                                         : i == 2 ? "#0891b2" : "#7c3aed"));
        pipeline->addWidget(chip);
        if (i < 3) {
            auto* arrow = new QLabel(">");
            arrow->setStyleSheet("color:#94a3b8;font-weight:700;");
            pipeline->addWidget(arrow);
        }
    }
    bannerLayout->addLayout(pipeline);

    auto* shell = new QWidget;
    auto* shellLayout = new QVBoxLayout(shell);
    shellLayout->setContentsMargins(12, 10, 12, 8);
    shellLayout->setSpacing(8);
    shellLayout->addWidget(banner);
    shellLayout->addWidget(tabs, 1);
    setCentralWidget(shell);

    // CPU Scheduling tab
    auto* schedulingPage = new QWidget;
    auto* scheduleLayout = new QVBoxLayout(schedulingPage);
    scheduleLayout->setContentsMargins(8, 8, 8, 8);
    scheduleLayout->setSpacing(12);

    auto* topRow = new QWidget;
    auto* topLayout = new QHBoxLayout(topRow);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(12);

    auto* processBox = new QGroupBox("Add Process");
    addCardShadow(processBox);
    auto* processForm = new QHBoxLayout(processBox);
    processForm->setContentsMargins(12, 12, 12, 12);
    processForm->setSpacing(10);
    processId_ = new QSpinBox;
    processId_->setRange(1, 100000);
    arrival_ = new QSpinBox;
    arrival_->setRange(0, 100000);
    burst_ = new QSpinBox;
    burst_->setRange(1, 1000);
    auto* addProcessButton = new QPushButton("Add Process");
    processForm->addWidget(new QLabel("Process ID"));
    processForm->addWidget(processId_, 1);
    processForm->addWidget(new QLabel("Arrival"));
    processForm->addWidget(arrival_, 1);
    processForm->addWidget(new QLabel("Burst"));
    processForm->addWidget(burst_, 1);
    processForm->addWidget(addProcessButton);
    topLayout->addWidget(processBox, 3);

    auto* processTableBox = new QGroupBox("Process Queue");
    addCardShadow(processTableBox);
    auto* processTableLayout = new QVBoxLayout(processTableBox);
    processTableLayout->setContentsMargins(10, 10, 10, 10);
    processTable_ = new QTableWidget;
    processTable_->setColumnCount(3);
    processTable_->setHorizontalHeaderLabels({"Process ID", "Arrival Time", "Burst Time"});
    processTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processTable_->setAlternatingRowColors(true);
    processTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    processTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    processTable_->setMinimumHeight(170);
    processTable_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    processTable_->verticalHeader()->setVisible(false);
    processTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    processTableLayout->addWidget(processTable_);
    topLayout->addWidget(processTableBox, 2);
    scheduleLayout->addWidget(topRow);

    auto* algorithmBox = new QGroupBox("Algorithm");
    addCardShadow(algorithmBox);
    auto* algorithmLayout = new QHBoxLayout(algorithmBox);
    algorithmLayout->setContentsMargins(12, 12, 12, 12);
    algorithm_ = new QComboBox;
    algorithm_->addItems({"FCFS", "SJF (Non-preemptive)", "Round Robin"});
    quantum_ = new QSpinBox;
    quantum_->setRange(1, 1000);
    quantum_->setValue(2);
    quantum_->setEnabled(false);
    auto* runButton = new QPushButton("Run Simulation");
    runButton->setStyleSheet("QPushButton { background:#f97316; }"
                             "QPushButton:hover { background:#ea580c; }"
                             "QPushButton:pressed { background:#c2410c; }");
    auto* reset = new QPushButton("Reset");
    algorithmLayout->addWidget(new QLabel("Scheduling Algorithm"));
    algorithmLayout->addWidget(algorithm_, 2);
    algorithmLayout->addWidget(new QLabel("Time Quantum"));
    algorithmLayout->addWidget(quantum_);
    algorithmLayout->addWidget(runButton);
    algorithmLayout->addWidget(reset);
    scheduleLayout->addWidget(algorithmBox);

    auto* chartBox = new QGroupBox("Gantt Timeline");
    addCardShadow(chartBox);
    auto* chartLayout = new QVBoxLayout(chartBox);
    chartLayout->setContentsMargins(10, 10, 10, 10);
    simulationStrip_ = new SimulationStrip;
    chartLayout->addWidget(simulationStrip_);

    gantt_ = new GanttWidget;
    gantt_->setMinimumHeight(146);
    auto* ganttScroll = new QScrollArea;
    ganttScroll->setWidget(gantt_);
    ganttScroll->setWidgetResizable(true);
    ganttScroll->setMinimumHeight(155);
    chartLayout->addWidget(ganttScroll);

    auto* controls = new QHBoxLayout;
    playButton_ = new QPushButton("Play");
    pauseButton_ = new QPushButton("Pause");
    stepButton_ = new QPushButton("Step");
    restartButton_ = new QPushButton("Restart");
    fullButton_ = new QPushButton("Show Full");
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(0, 5);
    speedSlider_->setValue(1);
    speedSlider_->setTickPosition(QSlider::TicksBelow);
    speedSlider_->setTickInterval(1);
    speedSlider_->setFixedWidth(150);
    speedLabel_ = new QLabel("1x");
    speedLabel_->setMinimumWidth(42);
    controls->addWidget(playButton_);
    controls->addWidget(pauseButton_);
    controls->addWidget(stepButton_);
    controls->addWidget(restartButton_);
    controls->addWidget(fullButton_);
    controls->addWidget(new QLabel("Speed"));
    controls->addWidget(speedSlider_);
    controls->addWidget(speedLabel_);
    controls->addStretch();
    chartLayout->addLayout(controls);
    scheduleLayout->addWidget(chartBox);

    auto* resultBox = new QGroupBox("Results");
    addCardShadow(resultBox);
    auto* resultLayout = new QVBoxLayout(resultBox);
    resultLayout->setContentsMargins(10, 10, 10, 10);
    resultsTable_ = new QTableWidget;
    resultsTable_->setColumnCount(7);
    resultsTable_->setHorizontalHeaderLabels({"Process","Arrival","Burst","Completion","Turnaround","Waiting","State"});
    resultsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resultsTable_->setAlternatingRowColors(true);
    resultsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    resultsTable_->setMinimumHeight(190);
    resultsTable_->verticalHeader()->setVisible(false);
    resultsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    resultLayout->addWidget(resultsTable_);
    auto* averages = new QHBoxLayout;
    avgWaiting_ = new QLabel("Average Waiting Time: 0.00");
    avgTurnaround_ = new QLabel("Average Turnaround Time: 0.00");
    avgWaiting_->setStyleSheet("background:#edf7ff;color:#1d4ed8;border-radius:7px;padding:9px;font-weight:700;");
    avgTurnaround_->setStyleSheet("background:#fff4e8;color:#c2410c;border-radius:7px;padding:9px;font-weight:700;");
    averages->addWidget(avgWaiting_, 1);
    averages->addWidget(avgTurnaround_, 1);
    resultLayout->addLayout(averages);
    scheduleLayout->addWidget(resultBox);

    auto* scheduleScroll = new QScrollArea;
    scheduleScroll->setWidgetResizable(true);
    scheduleScroll->setWidget(schedulingPage);
    tabs->addTab(scheduleScroll, "CPU Scheduling");

    // Resources tab
    auto* resourcePage = new QWidget;
    auto* resourceLayout = new QVBoxLayout(resourcePage);
    resourceLayout->setContentsMargins(8, 8, 8, 8);
    resourceLayout->setSpacing(12);

    auto* configure = new QGroupBox("Configure Resource");
    addCardShadow(configure);
    auto* configureLayout = new QHBoxLayout(configure);
    resourceName_ = new QLineEdit;
    resourceName_->setPlaceholderText("e.g. Printer");
    resourceTotal_ = new QSpinBox;
    resourceTotal_->setRange(1, 1000);
    auto* addResourceButton = new QPushButton("Add Resource");
    configureLayout->addWidget(new QLabel("Resource Name"));
    configureLayout->addWidget(resourceName_, 2);
    configureLayout->addWidget(new QLabel("Instances"));
    configureLayout->addWidget(resourceTotal_);
    configureLayout->addWidget(addResourceButton);
    resourceLayout->addWidget(configure);

    resourceTable_ = new QTableWidget;
    resourceTable_->setColumnCount(5);
    resourceTable_->setHorizontalHeaderLabels({"Resource","Total","Allocated","Available","Usage"});
    resourceTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resourceTable_->setAlternatingRowColors(true);
    resourceTable_->setMinimumHeight(150);
    resourceTable_->verticalHeader()->setVisible(false);
    resourceTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto* resourceStatusBox = new QGroupBox("Resource Status");
    addCardShadow(resourceStatusBox);
    auto* resourceStatusLayout = new QVBoxLayout(resourceStatusBox);
    resourceStatusLayout->addWidget(resourceTable_);
    resourceLayout->addWidget(resourceStatusBox);

    auto* actions = new QGroupBox("Request / Release");
    addCardShadow(actions);
    auto* actionsLayout = new QHBoxLayout(actions);
    resourceProcess_ = new QComboBox;
    resourceChoice_ = new QComboBox;
    resourceCount_ = new QSpinBox;
    resourceCount_->setRange(1, 1000);
    auto* request = new QPushButton("Request");
    auto* release = new QPushButton("Release");
    auto* terminate = new QPushButton("Terminate Process");
    actionsLayout->addWidget(new QLabel("Process"));
    actionsLayout->addWidget(resourceProcess_, 1);
    actionsLayout->addWidget(new QLabel("Resource"));
    actionsLayout->addWidget(resourceChoice_, 1);
    actionsLayout->addWidget(new QLabel("Count"));
    actionsLayout->addWidget(resourceCount_);
    actionsLayout->addWidget(request);
    actionsLayout->addWidget(release);
    actionsLayout->addWidget(terminate);
    resourceLayout->addWidget(actions);

    auto* graphBox = new QGroupBox("Resource Allocation Graph");
    addCardShadow(graphBox);
    auto* graphLayout = new QVBoxLayout(graphBox);
    resourceGraph_ = new ResourceGraphWidget;
    graphLayout->addWidget(resourceGraph_);
    resourceLayout->addWidget(graphBox);

    allocationTable_ = new QTableWidget;
    allocationTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    allocationTable_->setAlternatingRowColors(true);
    allocationTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    allocationTable_->verticalHeader()->setVisible(false);
    allocationTable_->verticalHeader()->setDefaultSectionSize(40);
    allocationTable_->horizontalHeader()->setFixedHeight(40);
    allocationTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    allocationTable_->setMinimumHeight(260);
    allocationTable_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    allocationTable_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    auto* allocationBox = new QGroupBox("Process Allocation");
    addCardShadow(allocationBox);
    allocationBox->setMinimumHeight(286);
    auto* allocationLayout = new QVBoxLayout(allocationBox);
    allocationLayout->setContentsMargins(10, 12, 10, 10);
    allocationLayout->addWidget(allocationTable_, 1);
    resourceLayout->addWidget(allocationBox);

    auto* deadlockBox = new QGroupBox("Deadlock Detection");
    addCardShadow(deadlockBox);
    auto* deadlockLayout = new QHBoxLayout(deadlockBox);
    auto* check = new QPushButton("Check Deadlock");
    deadlockLabel_ = new QLabel("No deadlock checked yet.");
    deadlockLabel_->setMinimumHeight(40);
    deadlockLabel_->setAlignment(Qt::AlignCenter);
    deadlockLabel_->setStyleSheet("background:#edf2f7;color:#475569;border-radius:7px;font-weight:700;");
    deadlockLayout->addWidget(check);
    deadlockLayout->addWidget(deadlockLabel_, 1);
    resourceLayout->addWidget(deadlockBox);

    eventLog_ = new QPlainTextEdit;
    eventLog_->setReadOnly(true);
    eventLog_->setMaximumHeight(120);
    eventLog_->setPlaceholderText("Resource events will appear here...");
    eventLog_->setStyleSheet("background:#0f172a;color:#e2e8f0;border:0;border-radius:8px;padding:8px;");
    auto* logBox = new QGroupBox("Event Log");
    addCardShadow(logBox);
    auto* logLayout = new QVBoxLayout(logBox);
    logLayout->addWidget(eventLog_);
    resourceLayout->addWidget(logBox);

    auto* resourceScroll = new QScrollArea;
    resourceScroll->setWidgetResizable(true);
    resourceScroll->setWidget(resourcePage);
    tabs->addTab(resourceScroll, "Resources and Deadlock");

    auto* synchronizationTab = new syncsim::SyncTab;
    tabs->addTab(synchronizationTab, "Synchronization");

    connect(addProcessButton, &QPushButton::clicked, this, &MainWindow::addProcess);
    connect(runButton, &QPushButton::clicked, this, &MainWindow::runSimulation);
    connect(addResourceButton, &QPushButton::clicked, this, &MainWindow::addResource);
    connect(request, &QPushButton::clicked, this, &MainWindow::requestResource);
    connect(release, &QPushButton::clicked, this, &MainWindow::releaseResource);
    connect(terminate, &QPushButton::clicked, this, &MainWindow::terminateProcess);
    connect(check, &QPushButton::clicked, this, &MainWindow::checkDeadlock);
    connect(reset, &QPushButton::clicked, this, &MainWindow::resetSimulation);
    connect(algorithm_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) { quantum_->setEnabled(index == 2); });
    connect(playButton_, &QPushButton::clicked, this, &MainWindow::playSimulation);
    connect(pauseButton_, &QPushButton::clicked, this, &MainWindow::pauseSimulation);
    connect(stepButton_, &QPushButton::clicked, this, &MainWindow::stepSimulation);
    connect(restartButton_, &QPushButton::clicked, this, &MainWindow::restartSteps);
    connect(fullButton_, &QPushButton::clicked, this, &MainWindow::showFullSimulation);
    connect(speedSlider_, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

    refreshProcessTable();
    refreshResourceControls();
    refreshResourceTables();
}

void MainWindow::showError(const std::string& message) {
    QMessageBox::warning(this, "Invalid input", QString::fromStdString(message));
}

void MainWindow::addProcess() {
    std::string error;
    if (!Validation::process(processes_, processId_->value(), arrival_->value(), burst_->value(), error)) {
        showError(error);
        return;
    }
    processes_.push_back({processId_->value(), arrival_->value(), burst_->value()});
    resources_.syncProcesses(processes_);
    refreshProcessTable();
    refreshResourceControls();
    refreshResourceTables();
    refreshResourceGraph();
    addEvent(QString("P%1 added: arrival %2, burst %3")
                  .arg(processId_->value()).arg(arrival_->value()).arg(burst_->value()));
}

void MainWindow::runSimulation() {
    std::string error;
    if (!Validation::canRun(processes_, error)) { showError(error); return; }
    if (algorithm_->currentIndex() == 2 && !Validation::quantum(quantum_->value(), error)) {
        showError(error); return;
    }
    Algorithm algorithm = algorithm_->currentIndex() == 0 ? Algorithm::FCFS
                        : algorithm_->currentIndex() == 1 ? Algorithm::SJF : Algorithm::RR;
    schedule_ = runSchedule(processes_, algorithm, quantum_->value());
    step_ = -1;
    clock_ = 0;
    gantt_->setSlices(schedule_.gantt);
    gantt_->showFull();
    simulationStrip_->updateForClock(0, processes_, schedule_.gantt);
    refreshResults();
    statusBar()->showMessage("Simulation ready");
}

QString MainWindow::stateText(PState state) const {
    switch (state) {
        case PState::Ready: return "Ready";
        case PState::Running: return "Running";
        case PState::Waiting: return "Waiting";
        case PState::Terminated: return "Terminated";
    }
    return "Ready";
}

void MainWindow::setHeaderStyle(QTableWidget* table) {
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setStretchLastSection(true);
}

void MainWindow::setStateBadge(QTableWidget* table, int row, int column, const QString& text) {
    auto* badge = centeredItem(text);
    QColor background = text == "Running" ? QColor("#DCFCE7")
                      : text == "Waiting" ? QColor("#FFEDD5")
                      : text == "Terminated" ? QColor("#DBEAFE")
                      : QColor("#FEF3C7");
    QColor foreground = text == "Running" ? QColor("#166534")
                      : text == "Waiting" ? QColor("#9A3412")
                      : text == "Terminated" ? QColor("#1E40AF")
                      : QColor("#92400E");
    badge->setBackground(background);
    badge->setForeground(foreground);
    table->setItem(row, column, badge);
}

void MainWindow::refreshProcessTable() {
    processTable_->setSortingEnabled(false);
    processTable_->setRowCount(static_cast<int>(processes_.size()));
    for (int row = 0; row < static_cast<int>(processes_.size()); ++row) {
        processTable_->setItem(row, 0, centeredItem(QString("P%1").arg(processes_[row].id)));
        processTable_->setItem(row, 1, centeredItem(QString::number(processes_[row].arrival)));
        processTable_->setItem(row, 2, centeredItem(QString::number(processes_[row].burst)));
        processTable_->setRowHeight(row, 32);
    }
    setHeaderStyle(processTable_);
}

void MainWindow::refreshResults() {
    resultsTable_->setSortingEnabled(false);
    resultsTable_->setRowCount(static_cast<int>(schedule_.rows.size()));
    for (int row = 0; row < static_cast<int>(schedule_.rows.size()); ++row) {
        const auto& result = schedule_.rows[row];
        QString state = "Ready";
        if (clock_ >= 0) {
            if (result.completion <= clock_) state = "Terminated";
            for (const auto& slice : schedule_.gantt) {
                if (slice.pid == result.id && clock_ >= slice.start && clock_ < slice.end) {
                    state = "Running";
                    break;
                }
            }
        }
        resultsTable_->setItem(row, 0, centeredItem(QString("P%1").arg(result.id)));
        resultsTable_->setItem(row, 1, centeredItem(QString::number(result.arrival)));
        resultsTable_->setItem(row, 2, centeredItem(QString::number(result.burst)));
        resultsTable_->setItem(row, 3, centeredItem(QString::number(result.completion)));
        resultsTable_->setItem(row, 4, centeredItem(QString::number(result.turnaround)));
        resultsTable_->setItem(row, 5, centeredItem(QString::number(result.waiting)));
        setStateBadge(resultsTable_, row, 6, state);
        resultsTable_->setRowHeight(row, 34);
    }
    avgWaiting_->setText("Average Waiting Time: " + QString::number(schedule_.avgWaiting, 'f', 2));
    avgTurnaround_->setText("Average Turnaround Time: " + QString::number(schedule_.avgTurnaround, 'f', 2));
    setHeaderStyle(resultsTable_);
}

void MainWindow::nextStep() { stepSimulation(); }
void MainWindow::restartSteps() { pauseSimulation(); clock_ = 0; step_ = -1; gantt_->setClock(0); refreshResults(); simulationStrip_->updateForClock(0, processes_, schedule_.gantt); }
void MainWindow::playSimulation() {
    if (schedule_.gantt.empty()) { showError("Run a simulation first."); return; }
    playbackTimer_->setInterval(std::max(40, static_cast<int>(1000.0 / playbackSpeed_)));
    clock_ = std::max(0, clock_);
    playbackTimer_->start();
}
void MainWindow::pauseSimulation() { playbackTimer_->stop(); }
void MainWindow::stepSimulation() {
    if (schedule_.gantt.empty()) { showError("Run a simulation first."); return; }
    int end = schedule_.gantt.back().end;
    if (clock_ < end) ++clock_;
    gantt_->setClock(clock_);
    simulationStrip_->updateForClock(clock_, processes_, schedule_.gantt);
    refreshResults();
}
void MainWindow::showFullSimulation() {
    pauseSimulation();
    clock_ = -1;
    gantt_->showFull();
    refreshResults();
}
void MainWindow::updateSimulationClock() {
    if (schedule_.gantt.empty()) { pauseSimulation(); return; }
    int end = schedule_.gantt.back().end;
    if (clock_ >= end) { pauseSimulation(); gantt_->setClock(end); return; }
    ++clock_;
    gantt_->setClock(clock_);
    simulationStrip_->updateForClock(clock_, processes_, schedule_.gantt);
    refreshResults();
}

void MainWindow::onSpeedChanged(int index) {
    static const double speeds[] = {0.5, 1.0, 1.5, 2.0, 3.0, 4.0};
    if (index < 0 || index > 5) return;

    playbackSpeed_ = speeds[index];
    static const char* labels[] = {"0.5x", "1x", "1.5x", "2x", "3x", "4x"};
    speedLabel_->setText(labels[index]);
    if (playbackTimer_->isActive())
        playbackTimer_->setInterval(std::max(40, static_cast<int>(1000.0 / playbackSpeed_)));
}

void MainWindow::addEvent(const QString& text) {
    if (eventLog_) eventLog_->appendPlainText(text);
}

void MainWindow::refreshResourceControls() {
    int processIndex = resourceProcess_->currentIndex();
    resourceProcess_->clear();
    for (const auto& process : processes_)
        resourceProcess_->addItem(QString("P%1").arg(process.id), process.id);
    if (processIndex >= 0 && processIndex < resourceProcess_->count())
        resourceProcess_->setCurrentIndex(processIndex);

    int resourceIndex = resourceChoice_->currentIndex();
    resourceChoice_->clear();
    for (const auto& resource : resources_.resources())
        resourceChoice_->addItem(QString::fromStdString(resource.name));
    if (resourceIndex >= 0 && resourceIndex < resourceChoice_->count())
        resourceChoice_->setCurrentIndex(resourceIndex);
}

void MainWindow::refreshResourceGraph() {
    static std::vector<int> ids;
    ids = resources_.processIds();
    resourceGraph_->setModel(&resources_, &ids);
}

void MainWindow::refreshResourceTables() {
    resourceTable_->setSortingEnabled(false);
    resourceTable_->setRowCount(static_cast<int>(resources_.resources().size()));
    for (int row = 0; row < static_cast<int>(resources_.resources().size()); ++row) {
        const auto& resource = resources_.resources()[row];
        int allocated = resource.total - resource.available;
        resourceTable_->setItem(row, 0, centeredItem(QString::fromStdString(resource.name)));
        resourceTable_->setItem(row, 1, centeredItem(QString::number(resource.total)));
        resourceTable_->setItem(row, 2, centeredItem(QString::number(allocated)));
        resourceTable_->setItem(row, 3, centeredItem(QString::number(resource.available)));
        auto* bar = new QProgressBar;
        bar->setRange(0, std::max(1, resource.total));
        bar->setValue(allocated);
        bar->setFormat(QString("%1 / %2").arg(allocated).arg(resource.total));
        bar->setStyleSheet("QProgressBar { border:0; background:#e2e8f0; height:16px;"
                           "border-radius:6px; text-align:center; color:#1e293b; }"
                           "QProgressBar::chunk { background:#7c3aed; border-radius:6px; }");
        resourceTable_->setCellWidget(row, 4, bar);
        resourceTable_->setRowHeight(row, 34);
    }
    setHeaderStyle(resourceTable_);
    refreshProcessAllocationTable();
    refreshResourceGraph();
}

void MainWindow::refreshProcessAllocationTable() {
    allocationTable_->setSortingEnabled(false);
    allocationTable_->setColumnCount(3 + static_cast<int>(resources_.resources().size()));
    QStringList headers{"Process", "State"};
    for (const auto& resource : resources_.resources())
        headers << QString::fromStdString(resource.name);
    headers << "Waiting for";
    allocationTable_->setHorizontalHeaderLabels(headers);

    allocationTable_->setRowCount(static_cast<int>(processes_.size()));
    for (int row = 0; row < static_cast<int>(processes_.size()); ++row) {
        int pid = processes_[row].id;
        allocationTable_->setItem(row, 0, centeredItem(QString("P%1").arg(pid)));
        setStateBadge(allocationTable_, row, 1, stateText(resources_.state(pid)));

        for (int resourceIndex = 0;
             resourceIndex < static_cast<int>(resources_.resources().size());
             ++resourceIndex) {
            allocationTable_->setItem(
                row,
                2 + resourceIndex,
                centeredItem(QString::number(resources_.allocation(pid, resourceIndex))));
        }

        int pendingResource = resources_.pendingRes(pid);
        QString waiting = "-";
        if (pendingResource >= 0) {
            waiting = QString("%1 (%2)")
                .arg(QString::fromStdString(
                    resources_.resources()[pendingResource].name))
                .arg(resources_.pendingCount(pid));
        }
        allocationTable_->setItem(row,
            allocationTable_->columnCount() - 1,
            centeredItem(waiting));
        allocationTable_->setRowHeight(row, 40);
    }
    allocationTable_->horizontalHeader()->setFixedHeight(40);
    allocationTable_->verticalHeader()->setVisible(false);
    allocationTable_->verticalHeader()->setDefaultSectionSize(40);
    allocationTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void MainWindow::addResource() {
    std::string error;
    std::vector<std::string> names;
    for (const auto& resource : resources_.resources()) names.push_back(resource.name);
    QString name = resourceName_->text();
    int total = resourceTotal_->value();
    if (!Validation::resource(name.toStdString(), total, names, error)) {
        showError(error); return;
    }
    if (!resources_.addResource(name.toStdString(), total, error)) {
        showError(error); return;
    }
    resourceName_->clear();
    refreshResourceControls();
    refreshResourceTables();
    addEvent(QString("Resource %1 added with %2 instances").arg(name).arg(total));
}

void MainWindow::requestResource() {
    if (resourceProcess_->currentIndex() < 0 || resourceChoice_->currentIndex() < 0) {
        showError("Select a process and a resource first."); return;
    }
    int pid = resourceProcess_->currentData().toInt();
    int res = resourceChoice_->currentIndex();
    int count = resourceCount_->value();
    std::string error;
    auto outcome = resources_.request(pid, res, count, error);
    if (outcome == ResourceManager::Outcome::Error) { showError(error); return; }
    QString resourceName = resourceChoice_->currentText();
    addEvent(outcome == ResourceManager::Outcome::Granted
             ? QString("P%1 requested %2 x%3: GRANTED").arg(pid).arg(resourceName).arg(count)
             : QString("P%1 requested %2 x%3: WAITING").arg(pid).arg(resourceName).arg(count));
    refreshResourceTables();
}

void MainWindow::releaseResource() {
    if (resourceProcess_->currentIndex() < 0 || resourceChoice_->currentIndex() < 0) {
        showError("Select a process and a resource first."); return;
    }
    int pid = resourceProcess_->currentData().toInt();
    int res = resourceChoice_->currentIndex();
    int count = resourceCount_->value();
    std::string error;
    if (!resources_.release(pid, res, count, error)) { showError(error); return; }
    addEvent(QString("P%1 released %2 x%3")
                 .arg(pid).arg(resourceChoice_->currentText()).arg(count));
    refreshResourceTables();
}

void MainWindow::terminateProcess() {
    if (resourceProcess_->currentIndex() < 0) {
        showError("Select a process first."); return;
    }
    int pid = resourceProcess_->currentData().toInt();
    resources_.terminate(pid);
    addEvent(QString("P%1 terminated: allocations released").arg(pid));
    refreshResourceTables();
}

void MainWindow::checkDeadlock() {
    auto result = DeadlockDetector::detect(resources_);
    refreshProcessAllocationTable();
    if (!result.deadlock) {
        deadlockLabel_->setText("No deadlock detected. The system is safe.");
        deadlockLabel_->setStyleSheet("background:#dcfce7;color:#166534;border-radius:7px;"
                                      "font-weight:700;");
        resourceGraph_->setDeadlockPids({});
        return;
    }
    QString names = "DEADLOCK DETECTED! Processes involved: ";
    for (int i = 0; i < static_cast<int>(result.pids.size()); ++i) {
        if (i) names += ", ";
        names += QString("P%1").arg(result.pids[i]);
    }
    deadlockLabel_->setText(names);
    deadlockLabel_->setStyleSheet("background:#fee2e2;color:#991b1b;border-radius:7px;"
                                  "font-weight:700;");
    resourceGraph_->setDeadlockPids(result.pids);
}

void MainWindow::resetSimulation() {
    pauseSimulation();
    processes_.clear();
    resources_.reset();
    schedule_ = {};
    step_ = -1;
    clock_ = 0;
    processId_->setValue(1);
    arrival_->setValue(0);
    burst_->setValue(1);
    algorithm_->setCurrentIndex(0);
    quantum_->setValue(2);
    resourceName_->clear();
    resourceTotal_->setValue(1);
    resourceCount_->setValue(1);
    gantt_->setSlices({});
    simulationStrip_->updateForClock(0, processes_, {});
    deadlockLabel_->setText("No deadlock checked yet.");
    deadlockLabel_->setStyleSheet("background:#edf2f7;color:#475569;"
                                  "border-radius:7px;font-weight:700;");
    resourceGraph_->setDeadlockPids({});
    eventLog_->clear();
    refreshProcessTable();
    refreshResourceControls();
    refreshResourceTables();
    refreshResults();
    statusBar()->showMessage("Ready - add a process to begin");
}
