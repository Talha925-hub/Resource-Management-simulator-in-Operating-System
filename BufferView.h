#pragma once

#include <QWidget>

#include <deque>

namespace syncsim {

class BufferView final : public QWidget {
public:
    explicit BufferView(QWidget* parent = nullptr);
    void setItems(const std::deque<int>& items, bool failed);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::deque<int> items_;
    bool failed_ = false;
};

} // namespace syncsim
