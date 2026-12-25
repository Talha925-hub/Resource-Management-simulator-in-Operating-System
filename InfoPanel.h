#pragma once

#include <QStringList>
#include <QWidget>

#include <functional>

class QPushButton;

namespace syncsim {

class InfoPanel final : public QWidget {
public:
    InfoPanel(const QString& title, const QStringList& bullets,
              const QString& note = QString(),
              const QString& actionText = QString(),
              std::function<void()> action = {},
              QWidget* parent = nullptr);

private:
    QPushButton* actionButton_ = nullptr;
};

} // namespace syncsim
