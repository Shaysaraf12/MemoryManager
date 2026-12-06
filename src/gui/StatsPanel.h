#pragma once

#include <QWidget>
#include <cstddef>

class MemoryPool;
class QGridLayout;
class QLabel;
class UsageBar;

// Usage bar + a grid of cards with every number MemoryPool exposes.
class StatsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit StatsPanel(QWidget* parent = nullptr);

    void refresh(const MemoryPool& pool, std::size_t poolSize);

private:
    struct Card
    {
        QLabel* value;
        QLabel* caption;
    };

    Card addCard(QGridLayout* grid, int row, int column,
                 const QString& title, const QString& tone);

    UsageBar* usageBar;
    QLabel* usageLegend;

    Card used;
    Card free;
    Card largest;
    Card fragmentation;
    Card allocations;
    Card freeBlocks;
    Card overhead;
    Card peak;
};
