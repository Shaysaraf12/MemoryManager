#include "MemoryMapView.h"

#include "Format.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include <algorithm>
#include <cmath>

namespace
{
    constexpr qreal kRowHeight = 18.0;
    constexpr qreal kRowGap = 6.0;

    const QColor kTrack("#1f2733");
    const QColor kHeader("#f59e0b");
    const QColor kUsed("#f43f5e");
    const QColor kFree("#2dd4bf");
    const QColor kFreeDim("#2a9d92");
}

MemoryMapView::MemoryMapView(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(120);
    setToolTipDuration(-1);
}

void MemoryMapView::setBlocks(std::vector<MemoryPool::BlockInfo> newBlocks,
                              std::size_t newHeaderSize, std::size_t newPoolSize)
{
    blocks = std::move(newBlocks);
    headerSize = newHeaderSize;
    poolSize = newPoolSize == 0 ? 1 : newPoolSize;
    hovered = -1;
    update();
}

// As many rows as fit in the widget; the whole pool is spread across them.
MemoryMapView::Layout MemoryMapView::layoutInfo() const
{
    const int rows = std::max(1, static_cast<int>((height() + kRowGap) / (kRowHeight + kRowGap)));
    const qreal rowWidth = std::max<qreal>(1.0, width());
    return { rows, rowWidth, static_cast<qreal>(poolSize) / (rows * rowWidth) };
}

QRectF MemoryMapView::rowRect(int row) const
{
    return QRectF(0, row * (kRowHeight + kRowGap), width(), kRowHeight);
}

// Paint the byte range [start, end) of the pool, splitting it across rows.
void MemoryMapView::fillRange(QPainter& painter, const Layout& layout,
                              std::size_t start, std::size_t end, const QColor& color) const
{
    qreal from = start / layout.bytesPerPixel;
    const qreal to = end / layout.bytesPerPixel;

    while (from < to)
    {
        const int row = static_cast<int>(from / layout.rowWidth);
        if (row >= layout.rows)
            break;

        const qreal rowStart = row * layout.rowWidth;
        const qreal segmentEnd = std::min(to, rowStart + layout.rowWidth);

        const QRectF r = rowRect(row);
        painter.fillRect(QRectF(r.left() + (from - rowStart), r.top(),
                                std::max<qreal>(segmentEnd - from, 1.0), r.height()),
                         color);
        from = segmentEnd;
    }
}

void MemoryMapView::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const Layout layout = layoutInfo();

    // Empty track for every row.
    for (int row = 0; row < layout.rows; row++)
    {
        QPainterPath path;
        path.addRoundedRect(rowRect(row), 4, 4);
        painter.fillPath(path, kTrack);
    }

    for (int i = 0; i < static_cast<int>(blocks.size()); i++)
    {
        const MemoryPool::BlockInfo& block = blocks[i];
        const std::size_t dataStart = block.offset + headerSize;
        const std::size_t dataEnd = dataStart + block.size;

        QColor data = block.isFree ? kFreeDim : kUsed;
        QColor header = kHeader;

        if (i == hovered)
        {
            data = block.isFree ? kFree : data.lighter(130);
            header = header.lighter(120);
        }

        fillRange(painter, layout, block.offset, dataStart, header);
        fillRange(painter, layout, dataStart, dataEnd, data);
    }
}

int MemoryMapView::blockAt(const QPoint& position) const
{
    const Layout layout = layoutInfo();
    const int row = static_cast<int>(position.y() / (kRowHeight + kRowGap));

    if (row < 0 || row >= layout.rows || !rowRect(row).contains(position))
        return -1;

    const qreal pixel = row * layout.rowWidth + position.x();
    const std::size_t byte = static_cast<std::size_t>(pixel * layout.bytesPerPixel);

    for (int i = 0; i < static_cast<int>(blocks.size()); i++)
    {
        const std::size_t end = blocks[i].offset + headerSize + blocks[i].size;
        if (byte >= blocks[i].offset && byte < end)
            return i;
    }

    return -1;
}

void MemoryMapView::mouseMoveEvent(QMouseEvent* event)
{
    const int index = blockAt(event->position().toPoint());

    if (index != hovered)
    {
        hovered = index;
        update();
    }

    if (index < 0)
    {
        QToolTip::hideText();
        return;
    }

    const MemoryPool::BlockInfo& block = blocks[index];

    QString text = QString("<b>Block %1</b> &nbsp;%2<br/>"
                           "offset&nbsp; %3<br/>"
                           "header&nbsp; %4<br/>"
                           "data&nbsp;&nbsp;&nbsp; %5")
                       .arg(index)
                       .arg(block.isFree ? "free" : "used")
                       .arg(block.offset)
                       .arg(gui::formatBytes(headerSize))
                       .arg(gui::formatBytes(block.size));

    if (!block.isFree)
        text += QString("<br/>asked&nbsp;&nbsp; %1").arg(gui::formatBytes(block.requestedSize));

    QToolTip::showText(event->globalPosition().toPoint(), text, this);
}

void MemoryMapView::leaveEvent(QEvent*)
{
    hovered = -1;
    QToolTip::hideText();
    update();
}
