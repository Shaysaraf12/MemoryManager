#pragma once

#include "MemoryPool.h"

#include <QFrame>
#include <cstddef>
#include <vector>

class MemoryMapView;
class QLabel;

// Card around MemoryMapView: title, the map itself and a legend.
class MemoryMapPanel : public QFrame
{
    Q_OBJECT

public:
    explicit MemoryMapPanel(QWidget* parent = nullptr);

    void setBlocks(std::vector<MemoryPool::BlockInfo> blocks,
                   std::size_t headerSize, std::size_t poolSize);

private:
    MemoryMapView* view;
    QLabel* summary;
};
