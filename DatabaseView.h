#pragma once

#include <QWidget>

#include <vector>

namespace syncsim {

class DatabaseView final : public QWidget {
public:
    explicit DatabaseView(QWidget* parent = nullptr);
    void setAccess(const std::vector<int>& readerPids, int writerPid);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<int> readers_;
    int writerPid_ = 0;
};

} // namespace syncsim
