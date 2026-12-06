#pragma once

#include "AllocationsPanel.h"
#include "MemoryPool.h"

#include <QWidget>
#include <cstddef>
#include <memory>
#include <vector>

class ControlPanel;
class MemoryMapPanel;
class StatsPanel;
class QLabel;

// Owns the MemoryPool and the list of pointers the user allocated through the UI.
// Uses only MemoryPool's public API.
class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void createPool(std::size_t size);
    void allocate(std::size_t size);
    void freeEntry(int id);
    void resizeEntry(int id);
    void freeAll();
    void setStrategy(AllocationStrategy strategy);

    void refresh();
    void report(const QString& message, bool ok);

    std::vector<AllocationsPanel::Entry>::iterator findEntry(int id);

    std::unique_ptr<MemoryPool> pool;
    std::size_t poolSize = 0;
    std::vector<AllocationsPanel::Entry> entries;
    int nextId = 1;

    ControlPanel* controls;
    StatsPanel* stats;
    AllocationsPanel* allocationsPanel;
    MemoryMapPanel* memoryMap;
    QLabel* poolChip;
    QLabel* statusLine;
};
