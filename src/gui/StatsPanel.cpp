#include "StatsPanel.h"

#include "Format.h"
#include "MemoryPool.h"
#include "UsageBar.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>

StatsPanel::StatsPanel(QWidget* parent)
    : QWidget(parent)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    // Usage overview
    QFrame* usageCard = new QFrame();
    usageCard->setObjectName("card");
    QVBoxLayout* usageLayout = new QVBoxLayout(usageCard);
    usageLayout->setContentsMargins(20, 16, 20, 16);
    usageLayout->setSpacing(10);

    QLabel* usageTitle = new QLabel("Pool usage");
    usageTitle->setObjectName("cardTitle");

    usageBar = new UsageBar();

    usageLegend = new QLabel();
    usageLegend->setObjectName("legend");
    usageLegend->setTextFormat(Qt::RichText);

    usageLayout->addWidget(usageTitle);
    usageLayout->addWidget(usageBar);
    usageLayout->addWidget(usageLegend);
    layout->addWidget(usageCard);

    // Stat cards
    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(14);

    used          = addCard(grid, 0, 0, "Used memory",       "rose");
    free          = addCard(grid, 0, 1, "Free memory",       "teal");
    largest       = addCard(grid, 0, 2, "Largest free block", "teal");
    fragmentation = addCard(grid, 0, 3, "Fragmentation",     "amber");
    allocations   = addCard(grid, 1, 0, "Allocations",       "rose");
    freeBlocks    = addCard(grid, 1, 1, "Free blocks",       "teal");
    overhead      = addCard(grid, 1, 2, "Metadata overhead", "amber");
    peak          = addCard(grid, 1, 3, "Peak used",         "violet");

    layout->addLayout(grid);
}

StatsPanel::Card StatsPanel::addCard(QGridLayout* grid, int row, int column,
                                     const QString& title, const QString& tone)
{
    QFrame* frame = new QFrame();
    frame->setObjectName("statCard");

    QVBoxLayout* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(2);

    QLabel* titleLabel = new QLabel(title.toUpper());
    titleLabel->setObjectName("statTitle");

    QLabel* value = new QLabel("-");
    value->setObjectName("statValue");
    value->setProperty("tone", tone);

    QLabel* caption = new QLabel(" ");
    caption->setObjectName("statCaption");

    layout->addWidget(titleLabel);
    layout->addWidget(value);
    layout->addWidget(caption);

    grid->addWidget(frame, row, column);
    return { value, caption };
}

void StatsPanel::refresh(const MemoryPool& pool, std::size_t poolSize)
{
    using gui::formatBytes;

    const std::size_t usedBytes = pool.getUsedMemory();
    const std::size_t freeBytes = pool.getFreeMemory();
    const std::size_t largestBytes = pool.getLargestFreeBlock();
    const std::size_t overheadBytes = pool.getMetadataOverhead();
    const std::size_t peakBytes = pool.getPeakUsedMemory();
    const std::size_t allocationCount = pool.getAllocationCount();
    const std::size_t freeBlockCount = pool.getFreeBlockCount();
    const double fragmentationRatio = pool.getFragmentation();

    auto percentOfPool = [poolSize](std::size_t bytes)
    {
        return QString("%1% of pool").arg(100.0 * bytes / poolSize, 0, 'f', 1);
    };

    used.value->setText(formatBytes(usedBytes));
    used.caption->setText(percentOfPool(usedBytes));

    free.value->setText(formatBytes(freeBytes));
    free.caption->setText(percentOfPool(freeBytes));

    largest.value->setText(formatBytes(largestBytes));
    largest.caption->setText("biggest single request that fits");

    fragmentation.value->setText(QString("%1%").arg(fragmentationRatio * 100.0, 0, 'f', 1));
    fragmentation.caption->setText("1 - largest / total free");

    allocations.value->setText(QString::number(allocationCount));
    allocations.caption->setText("live blocks in use");

    freeBlocks.value->setText(QString::number(freeBlockCount));
    freeBlocks.caption->setText("entries in free list");

    overhead.value->setText(formatBytes(overheadBytes));
    overhead.caption->setText("block headers");

    peak.value->setText(formatBytes(peakBytes));
    peak.caption->setText(percentOfPool(peakBytes));

    usageBar->setValues(usedBytes, overheadBytes, freeBytes, poolSize);

    usageLegend->setText(QString(
        "<span style='color:#f43f5e'>&#9632;</span> used %1 &nbsp;&nbsp; "
        "<span style='color:#f59e0b'>&#9632;</span> headers %2 &nbsp;&nbsp; "
        "<span style='color:#2dd4bf'>&#9632;</span> free %3 &nbsp;&nbsp; "
        "<span style='color:#6b7686'>of %4</span>")
        .arg(formatBytes(usedBytes), formatBytes(overheadBytes),
             formatBytes(freeBytes), formatBytes(poolSize)));
}
