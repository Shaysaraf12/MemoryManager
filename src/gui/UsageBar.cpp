#include "UsageBar.h"

#include <QPainter>
#include <QPainterPath>

UsageBar::UsageBar(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(22);
}

void UsageBar::setValues(std::size_t usedBytes, std::size_t headerBytes,
                         std::size_t freeBytes, std::size_t totalBytes)
{
    used = usedBytes;
    headers = headerBytes;
    free = freeBytes;
    total = totalBytes == 0 ? 1 : totalBytes;
    update();
}

void UsageBar::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF area = rect();
    const qreal radius = area.height() / 2.0;

    QPainterPath clip;
    clip.addRoundedRect(area, radius, radius);
    painter.setClipPath(clip);

    painter.fillRect(area, QColor("#1f2733"));

    const struct { std::size_t bytes; QColor color; } segments[] = {
        { used,    QColor("#f43f5e") },
        { headers, QColor("#f59e0b") },
        { free,    QColor("#2dd4bf") },
    };

    qreal x = area.left();
    for (const auto& segment : segments)
    {
        const qreal width = area.width() * static_cast<qreal>(segment.bytes) / total;
        painter.fillRect(QRectF(x, area.top(), width, area.height()), segment.color);
        x += width;
    }
}
