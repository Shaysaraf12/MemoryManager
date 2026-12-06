#include "MainWindow.h"

#include "ControlPanel.h"
#include "Format.h"
#include "MemoryMapPanel.h"
#include "StatsPanel.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>

namespace
{
    QString strategyName(AllocationStrategy strategy)
    {
        switch (strategy)
        {
            case AllocationStrategy::FirstFit: return "First Fit";
            case AllocationStrategy::BestFit:  return "Best Fit";
            case AllocationStrategy::WorstFit: return "Worst Fit";
        }
        return "?";
    }
}

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("window");
    setWindowTitle("MemoryManager");
    setMinimumSize(1180, 780);

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 18);
    root->setSpacing(18);

    // Header
    QHBoxLayout* header = new QHBoxLayout();

    QVBoxLayout* titles = new QVBoxLayout();
    titles->setSpacing(2);
    QLabel* title = new QLabel("MemoryManager");
    title->setObjectName("appTitle");
    QLabel* subtitle = new QLabel("free-list allocator · live view");
    subtitle->setObjectName("appSubtitle");
    titles->addWidget(title);
    titles->addWidget(subtitle);

    poolChip = new QLabel();
    poolChip->setObjectName("chip");

    header->addLayout(titles);
    header->addStretch(1);
    header->addWidget(poolChip, 0, Qt::AlignVCenter);
    root->addLayout(header);

    // Body
    QHBoxLayout* body = new QHBoxLayout();
    body->setSpacing(18);

    controls = new ControlPanel();
    body->addWidget(controls);

    QVBoxLayout* right = new QVBoxLayout();
    right->setSpacing(14);

    stats = new StatsPanel();
    right->addWidget(stats);

    QHBoxLayout* lower = new QHBoxLayout();
    lower->setSpacing(14);
    allocationsPanel = new AllocationsPanel();
    lower->addWidget(allocationsPanel, 3);
    memoryMap = new MemoryMapPanel();
    lower->addWidget(memoryMap, 2);
    right->addLayout(lower, 1);

    body->addLayout(right, 1);
    root->addLayout(body, 1);

    // Status line
    statusLine = new QLabel();
    statusLine->setObjectName("statusLine");
    root->addWidget(statusLine);

    connect(controls, &ControlPanel::allocateRequested, this, &MainWindow::allocate);
    connect(controls, &ControlPanel::strategyChanged, this, &MainWindow::setStrategy);
    connect(controls, &ControlPanel::newPoolRequested, this, &MainWindow::createPool);
    connect(controls, &ControlPanel::freeAllRequested, this, &MainWindow::freeAll);
    connect(allocationsPanel, &AllocationsPanel::freeRequested, this, &MainWindow::freeEntry);
    connect(allocationsPanel, &AllocationsPanel::resizeRequested, this, &MainWindow::resizeEntry);

    createPool(controls->poolSizeBytes());
}

void MainWindow::createPool(std::size_t size)
{
    // Old pointers die with the old pool.
    entries.clear();
    nextId = 1;

    pool = std::make_unique<MemoryPool>(size);
    pool->setAllocationStrategy(controls->strategy());
    poolSize = size;

    poolChip->setText(QString("pool  %1").arg(gui::formatBytes(size)));
    report(QString("New pool of %1 created").arg(gui::formatBytes(size)), true);
    refresh();
}

void MainWindow::allocate(std::size_t size)
{
    void* ptr = pool->allocate(size);

    if (ptr == nullptr)
    {
        report(QString("allocate(%1) failed: no free block is large enough").arg(size), false);
        refresh();
        return;
    }

    entries.push_back({ nextId++, ptr, size });
    report(QString("allocate(%1) -> %2  [%3]")
               .arg(size)
               .arg(gui::formatAddress(ptr))
               .arg(strategyName(controls->strategy())),
           true);
    refresh();
}

void MainWindow::freeEntry(int id)
{
    auto it = findEntry(id);
    if (it == entries.end())
        return;

    pool->deallocate(it->ptr);
    report(QString("deallocate(%1)  #%2").arg(gui::formatAddress(it->ptr)).arg(id), true);
    entries.erase(it);
    refresh();
}

void MainWindow::resizeEntry(int id)
{
    auto it = findEntry(id);
    if (it == entries.end())
        return;

    bool ok = false;
    const int newSize = QInputDialog::getInt(
        this, "Resize allocation",
        QString("New size for #%1 (bytes):").arg(id),
        static_cast<int>(it->size), 1, 16 * 1024 * 1024, 1, &ok);

    if (!ok)
        return;

    void* newPtr = pool->reallocate(it->ptr, static_cast<std::size_t>(newSize));

    if (newPtr == nullptr)
    {
        // reallocate leaves the old block untouched when it fails.
        report(QString("reallocate(#%1, %2) failed: block kept as is").arg(id).arg(newSize), false);
        refresh();
        return;
    }

    const bool moved = newPtr != it->ptr;
    report(QString("reallocate(#%1, %2) -> %3  %4")
               .arg(id)
               .arg(newSize)
               .arg(gui::formatAddress(newPtr))
               .arg(moved ? "(moved)" : "(in place)"),
           true);

    it->ptr = newPtr;
    it->size = static_cast<std::size_t>(newSize);
    refresh();
}

void MainWindow::freeAll()
{
    if (entries.empty())
    {
        report("Nothing to free", true);
        return;
    }

    for (const auto& entry : entries)
        pool->deallocate(entry.ptr);

    report(QString("Freed %1 allocation(s)").arg(entries.size()), true);
    entries.clear();
    refresh();
}

void MainWindow::setStrategy(AllocationStrategy strategy)
{
    pool->setAllocationStrategy(strategy);
    report(QString("Strategy: %1").arg(strategyName(strategy)), true);
}

void MainWindow::refresh()
{
    stats->refresh(*pool, poolSize);
    allocationsPanel->setEntries(entries);

    // Every block has exactly one header, so overhead / block count = header size.
    std::vector<MemoryPool::BlockInfo> blocks = pool->getBlocks();
    const std::size_t headerSize = blocks.empty() ? 0 : pool->getMetadataOverhead() / blocks.size();
    memoryMap->setBlocks(std::move(blocks), headerSize, poolSize);
}

void MainWindow::report(const QString& message, bool ok)
{
    statusLine->setText(QString("%1  %2").arg(ok ? "●" : "✕", message));
    statusLine->setProperty("state", ok ? "ok" : "error");

    // Re-apply the stylesheet so the [state=...] selector takes effect.
    statusLine->style()->unpolish(statusLine);
    statusLine->style()->polish(statusLine);
}

std::vector<AllocationsPanel::Entry>::iterator MainWindow::findEntry(int id)
{
    return std::find_if(entries.begin(), entries.end(),
                        [id](const AllocationsPanel::Entry& e) { return e.id == id; });
}
