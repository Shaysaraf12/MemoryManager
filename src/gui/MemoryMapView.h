#pragma once

#include "MemoryPool.h"

#include <QWidget>
#include <cstddef>
#include <vector>

// Draws the pool as one long strip, wrapped into rows like text.
// Every block is a header (amber) followed by its data (rose = used, teal = free).
// Hovering a block shows its details.
class MemoryMapView : public QWidget
{
    Q_OBJECT

public:
    explicit MemoryMapView(QWidget* parent = nullptr);

    void setBlocks(std::vector<MemoryPool::BlockInfo> blocks,
                   std::size_t headerSize, std::size_t poolSize);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Layout
    {
        int rows;
        qreal rowWidth;
        qreal bytesPerPixel;
    };

    Layout layoutInfo() const;
    QRectF rowRect(int row) const;
    void fillRange(QPainter& painter, const Layout& layout,
                   std::size_t start, std::size_t end, const QColor& color) const;
    int blockAt(const QPoint& position) const;

    std::vector<MemoryPool::BlockInfo> blocks;
    std::size_t headerSize = 0;
    std::size_t poolSize = 1;
    int hovered = -1;
};
