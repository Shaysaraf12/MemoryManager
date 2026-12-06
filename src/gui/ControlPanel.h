#pragma once

#include "MemoryPool.h"

#include <QFrame>
#include <cstddef>

class QSpinBox;
class QSlider;
class QButtonGroup;

// Left-hand card: pool size, allocation size, strategy and actions.
// It only emits requests; MainWindow talks to the MemoryPool.
class ControlPanel : public QFrame
{
    Q_OBJECT

public:
    explicit ControlPanel(QWidget* parent = nullptr);

    std::size_t poolSizeBytes() const;
    AllocationStrategy strategy() const;

signals:
    void allocateRequested(std::size_t size);
    void strategyChanged(AllocationStrategy strategy);
    void newPoolRequested(std::size_t poolSize);
    void freeAllRequested();

private:
    QSpinBox* poolSizeSpin;
    QSlider* sizeSlider;
    QSpinBox* sizeSpin;
    QButtonGroup* strategyGroup;
};
