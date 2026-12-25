#include "InfoPanel.h"

#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace syncsim {

InfoPanel::InfoPanel(const QString& title, const QStringList& bullets,
                     const QString& note, const QString& actionText,
                     std::function<void()> action, QWidget* parent)
    : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    auto* heading = new QLabel(title);
    heading->setStyleSheet("font-size:20px;font-weight:700;color:#f1f5f9;");
    layout->addWidget(heading);

    auto* card = new QFrame;
    card->setStyleSheet("QFrame { background:#111c2f;border:1px solid #2b3b54;"
                        "border-radius:12px; }");
    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(16);
    shadow->setOffset(0, 3);
    shadow->setColor(QColor(0, 0, 0, 90));
    card->setGraphicsEffect(shadow);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(10);
    for (const QString& bullet : bullets) {
        auto* line = new QLabel(QString("•  %1").arg(bullet));
        line->setWordWrap(true);
        line->setStyleSheet("color:#dbe7f5;font-size:13px;padding:3px;");
        cardLayout->addWidget(line);
    }
    if (!note.isEmpty()) {
        auto* noteLabel = new QLabel(note);
        noteLabel->setWordWrap(true);
        noteLabel->setStyleSheet("background:#1e3a5f;color:#bfdbfe;border-radius:8px;"
                                 "padding:10px;font-weight:600;");
        cardLayout->addWidget(noteLabel);
    }
    if (!actionText.isEmpty()) {
        actionButton_ = new QPushButton(actionText);
        cardLayout->addWidget(actionButton_, 0, Qt::AlignLeft);
        QObject::connect(actionButton_, &QPushButton::clicked, this,
                         [action = std::move(action)] {
                             if (action) {
                                 action();
                             }
                         });
    }
    cardLayout->addStretch();
    layout->addWidget(card, 1);
}

} // namespace syncsim
