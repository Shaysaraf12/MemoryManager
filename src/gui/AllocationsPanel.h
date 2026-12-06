#pragma once

#include <QFrame>
#include <cstddef>
#include <vector>

class QLabel;
class QTableWidget;

// Table of the allocations this window made. MainWindow owns the list;
// this panel only shows it and asks to free or resize an entry.
class AllocationsPanel : public QFrame
{
    Q_OBJECT

public:
    struct Entry
    {
        int id;
        void* ptr;
        std::size_t size;
    };

    explicit AllocationsPanel(QWidget* parent = nullptr);

    void setEntries(const std::vector<Entry>& entries);

signals:
    void freeRequested(int id);
    void resizeRequested(int id);

private:
    QTableWidget* table;
    QLabel* emptyHint;
};
