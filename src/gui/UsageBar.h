#pragma once

#include <QWidget>
#include <cstddef>

// Horizontal bar split into used / header / free proportions of the pool.
// It shows totals only, not where each block sits in memory.
class UsageBar : public QWidget
{
    Q_OBJECT

public:
    explicit UsageBar(QWidget* parent = nullptr);

    void setValues(std::size_t used, std::size_t headers, std::size_t free, std::size_t total);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::size_t used = 0;
    std::size_t headers = 0;
    std::size_t free = 0;
    std::size_t total = 1;
};
