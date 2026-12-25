#include "SyncTab.h"

#include "InfoPanel.h"
#include "ClassicProblemsPage.h"
#include "MonitorPage.h"
#include "SyncSimulationPage.h"

#include <QListWidget>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace syncsim {
namespace {

QWidget* scrollPage(QWidget* page) {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(page);
    return scroll;
}

InfoPanel* infoPage(const QString& title, const QStringList& bullets,
                    const QString& note = QString(),
                    const QString& buttonText = QString(),
                    std::function<void()> action = {}) {
    return new InfoPanel(title, bullets, note, buttonText, std::move(action));
}

} // namespace

SyncTab::SyncTab(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto* splitter = new QSplitter(Qt::Horizontal);
    topics_ = new QListWidget;
    topics_->addItems({
        "1. Background",
        "2. The Critical-Section Problem",
        "3. Peterson's Solution",
        "4. Synchronization Hardware",
        "5. Semaphores",
        "6. Classic Problems of Synchronization",
        "7. Monitors",
        "8. Synchronization Examples",
        "9. Atomic Transactions"
    });
    topics_->setMinimumWidth(225);
    topics_->setMaximumWidth(285);
    topics_->setCurrentRow(0);
    topics_->setStyleSheet("QListWidget { background:#111c2f;border:1px solid #2b3b54;"
                           "border-radius:10px;padding:5px;color:#dbe7f5; }"
                           "QListWidget::item { padding:11px 8px;border-radius:6px; }"
                           "QListWidget::item:selected { background:#1e3a5f;color:#bfdbfe;"
                           "font-weight:700; }");
    pages_ = new QStackedWidget;

    auto* background = infoPage(
        "Synchronization Background",
        {"Cooperating processes can affect one another while executing.",
         "Processes may share data through shared memory or communicate by messages.",
         "Concurrent access to shared data can produce inconsistent results.",
         "A race condition occurs when an outcome depends on execution order.",
         "The critical section is the code that accesses shared data.",
         "Synchronization coordinates access and preserves data consistency."},
        "Open the shared-counter simulation to see how interleaving can lose an update.",
        "Open shared-counter demo",
        [this] { topics_->setCurrentRow(1); });
    pages_->addWidget(scrollPage(background));

    pages_->addWidget(scrollPage(new SyncSimulationPage(
        SyncSimulationPage::Kind::Race)));
    pages_->addWidget(scrollPage(new SyncSimulationPage(
        SyncSimulationPage::Kind::Peterson)));
    pages_->addWidget(scrollPage(new SyncSimulationPage(
        SyncSimulationPage::Kind::Hardware)));
    pages_->addWidget(scrollPage(new SyncSimulationPage(
        SyncSimulationPage::Kind::Semaphore)));

    pages_->addWidget(scrollPage(new ClassicProblemsPage));
    pages_->addWidget(scrollPage(new MonitorPage));

    pages_->addWidget(scrollPage(infoPage(
        "Synchronization Examples",
        {"Windows provides dispatcher objects, including mutexes, semaphores, and events.",
         "Windows critical-section objects provide mutual exclusion within a process.",
         "Linux uses atomic operations, mutex locks, spinlocks, and semaphores.",
         "POSIX threads provide mutex locks, semaphores, and condition variables.",
         "Java's synchronized methods and blocks use an object's monitor.",
         "Java wait, notify, and notifyAll support monitor condition coordination."})));
    pages_->addWidget(scrollPage(infoPage(
        "Atomic Transactions",
        {"A transaction is a logical unit of work that should complete as a whole.",
         "Atomicity means either all transaction actions take effect or none do.",
         "Consistency preserves the database's integrity constraints.",
         "Isolation limits interference between concurrent transactions.",
         "Durability preserves committed changes after a failure.",
         "Write-ahead logging records recovery information before data updates.",
         "Rollback undoes incomplete work; commit records successful completion.",
         "Checkpoints limit how much log history recovery must process."})));

    splitter->addWidget(topics_);
    splitter->addWidget(pages_);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter);

    connect(topics_, &QListWidget::currentRowChanged,
            pages_, &QStackedWidget::setCurrentIndex);
}

} // namespace syncsim
