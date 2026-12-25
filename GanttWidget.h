#pragma once

#include "core/Types.h"
#include <QWidget>
#include <vector>

class GanttWidget : public QWidget {
    Q_OBJECT
public:
    explicit GanttWidget(QWidget* parent = nullptr);
    void setSlices(const std::vector<GanttSlice>& slices);
    void setClock(int clock);
    void showFull();
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    std::vector<GanttSlice> slices_;
    int clock_ = -1;
};
