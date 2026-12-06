#include "MemoryMapPanel.h"

#include "MemoryMapView.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include <algorithm>

MemoryMapPanel::MemoryMapPanel(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("card");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(10);

    QHBoxLayout* titleRow = new QHBoxLayout();
    QLabel* title = new QLabel("Memory map");
    title->setObjectName("cardTitle");
    summary = new QLabel();
    summary->setObjectName("legend");
    titleRow->addWidget(title);
    titleRow->addStretch(1);
    titleRow->addWidget(summary);
    layout->addLayout(titleRow);

    view = new MemoryMapView();
    layout->addWidget(view, 1);

    QLabel* legend = new QLabel(
        "<span style='color:#f59e0b'>&#9632;</span> header &nbsp;&nbsp; "
        "<span style='color:#f43f5e'>&#9632;</span> used &nbsp;&nbsp; "
        "<span style='color:#2a9d92'>&#9632;</span> free");
    legend->setObjectName("legend");
    legend->setTextFormat(Qt::RichText);
    legend->setWordWrap(true);   // don't let the legend widen the card
    layout->addWidget(legend);
}

void MemoryMapPanel::setBlocks(std::vector<MemoryPool::BlockInfo> blocks,
                               std::size_t headerSize, std::size_t poolSize)
{
    const auto freeCount = std::count_if(blocks.begin(), blocks.end(),
                                         [](const MemoryPool::BlockInfo& b) { return b.isFree; });

    summary->setText(QString("%1 blocks · %2 free").arg(blocks.size()).arg(freeCount));
    view->setBlocks(std::move(blocks), headerSize, poolSize);
}
