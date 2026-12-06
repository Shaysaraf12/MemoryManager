#include "AllocationsPanel.h"

#include "Format.h"

#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

AllocationsPanel::AllocationsPanel(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("card");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(10);

    QLabel* title = new QLabel("Allocations");
    title->setObjectName("cardTitle");
    layout->addWidget(title);

    table = new QTableWidget(0, 4);
    table->setHorizontalHeaderLabels({ "#", "Address", "Requested", "" });
    table->verticalHeader()->hide();
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setFocusPolicy(Qt::NoFocus);
    table->setShowGrid(false);
    table->verticalHeader()->setDefaultSectionSize(38);

    QHeaderView* header = table->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    emptyHint = new QLabel("Nothing allocated yet. Pick a size and press Allocate.");
    emptyHint->setObjectName("hint");
    emptyHint->setAlignment(Qt::AlignCenter);

    layout->addWidget(table, 1);
    layout->addWidget(emptyHint, 1);
}

void AllocationsPanel::setEntries(const std::vector<Entry>& entries)
{
    const bool empty = entries.empty();
    table->setVisible(!empty);
    emptyHint->setVisible(empty);

    // Drop the old rows (and their button widgets) before rebuilding.
    table->setRowCount(0);
    table->setRowCount(static_cast<int>(entries.size()));

    for (int row = 0; row < static_cast<int>(entries.size()); row++)
    {
        const Entry& entry = entries[row];

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(entry.id));
        QTableWidgetItem* addressItem = new QTableWidgetItem(gui::formatAddress(entry.ptr));
        QTableWidgetItem* sizeItem = new QTableWidgetItem(gui::formatBytes(entry.size));

        addressItem->setFont(QFont("DejaVu Sans Mono"));
        idItem->setForeground(QColor("#6b7686"));

        table->setItem(row, 0, idItem);
        table->setItem(row, 1, addressItem);
        table->setItem(row, 2, sizeItem);

        QWidget* actions = new QWidget();
        QHBoxLayout* actionsLayout = new QHBoxLayout(actions);
        actionsLayout->setContentsMargins(4, 2, 4, 2);
        actionsLayout->setSpacing(6);

        QPushButton* resizeButton = new QPushButton("Resize");
        resizeButton->setObjectName("rowButton");
        QPushButton* freeButton = new QPushButton("Free");
        freeButton->setObjectName("rowDangerButton");

        actionsLayout->addWidget(resizeButton);
        actionsLayout->addWidget(freeButton);

        const int id = entry.id;
        connect(resizeButton, &QPushButton::clicked, this, [this, id]() { emit resizeRequested(id); });
        connect(freeButton, &QPushButton::clicked, this, [this, id]() { emit freeRequested(id); });

        table->setCellWidget(row, 3, actions);
    }
}
