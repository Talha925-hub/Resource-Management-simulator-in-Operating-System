#pragma once

#include <QWidget>

class QListWidget;
class QStackedWidget;

namespace syncsim {

class SyncTab final : public QWidget {
public:
    explicit SyncTab(QWidget* parent = nullptr);

private:
    QListWidget* topics_ = nullptr;
    QStackedWidget* pages_ = nullptr;
};

} // namespace syncsim
