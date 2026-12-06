#include "ControlPanel.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

namespace
{
    constexpr int kSliderMax = 4096;

    QLabel* sectionLabel(const QString& text)
    {
        QLabel* label = new QLabel(text);
        label->setObjectName("sectionLabel");
        return label;
    }

    QString strategyDescription(AllocationStrategy strategy)
    {
        switch (strategy)
        {
            case AllocationStrategy::FirstFit:
                return "Takes the first free block that is big enough. Fast, but tends to split blocks near the start.";
            case AllocationStrategy::BestFit:
                return "Takes the smallest free block that fits. Leaves big blocks intact, but creates tiny leftovers.";
            case AllocationStrategy::WorstFit:
                return "Takes the largest free block. Leftovers stay usable, but big blocks get used up.";
        }
        return {};
    }
}

ControlPanel::ControlPanel(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("card");
    setFixedWidth(300);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(10);

    QLabel* title = new QLabel("Controls");
    title->setObjectName("cardTitle");
    layout->addWidget(title);

    // Pool
    layout->addSpacing(6);
    layout->addWidget(sectionLabel("POOL SIZE"));

    QHBoxLayout* poolRow = new QHBoxLayout();
    poolSizeSpin = new QSpinBox();
    poolSizeSpin->setRange(1, 16 * 1024);
    poolSizeSpin->setValue(64);
    poolSizeSpin->setSuffix(" KB");

    QPushButton* newPoolButton = new QPushButton("New pool");
    newPoolButton->setObjectName("ghostButton");
    newPoolButton->setToolTip("Discard the current pool and create an empty one");

    poolRow->addWidget(poolSizeSpin, 1);
    poolRow->addWidget(newPoolButton);
    layout->addLayout(poolRow);

    // Allocation size
    layout->addSpacing(10);
    layout->addWidget(sectionLabel("ALLOCATION SIZE"));

    sizeSpin = new QSpinBox();
    sizeSpin->setRange(1, 16 * 1024 * 1024);
    sizeSpin->setValue(256);
    sizeSpin->setSuffix(" B");

    sizeSlider = new QSlider(Qt::Horizontal);
    sizeSlider->setRange(1, kSliderMax);
    sizeSlider->setValue(256);

    layout->addWidget(sizeSpin);
    layout->addWidget(sizeSlider);

    // Keep slider and spin box in sync; the spin box may go past the slider range.
    connect(sizeSlider, &QSlider::valueChanged, this, [this](int value)
    {
        QSignalBlocker block(sizeSpin);
        sizeSpin->setValue(value);
    });

    connect(sizeSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int value)
    {
        QSignalBlocker block(sizeSlider);
        sizeSlider->setValue(qMin(value, kSliderMax));
    });

    // Strategy
    layout->addSpacing(10);
    layout->addWidget(sectionLabel("STRATEGY"));

    QHBoxLayout* strategyRow = new QHBoxLayout();
    strategyRow->setSpacing(0);
    strategyGroup = new QButtonGroup(this);
    strategyGroup->setExclusive(true);

    const struct { const char* text; AllocationStrategy value; const char* position; } strategies[] = {
        { "First", AllocationStrategy::FirstFit, "left" },
        { "Best",  AllocationStrategy::BestFit,  "middle" },
        { "Worst", AllocationStrategy::WorstFit, "right" },
    };

    for (const auto& s : strategies)
    {
        QPushButton* button = new QPushButton(s.text);
        button->setObjectName("segment");
        button->setProperty("position", s.position);
        button->setCheckable(true);
        button->setToolTip(QString("%1 Fit").arg(s.text));
        strategyGroup->addButton(button, static_cast<int>(s.value));
        strategyRow->addWidget(button);
    }

    strategyGroup->button(static_cast<int>(AllocationStrategy::FirstFit))->setChecked(true);
    layout->addLayout(strategyRow);

    QLabel* strategyHint = new QLabel(strategyDescription(AllocationStrategy::FirstFit));
    strategyHint->setObjectName("strategyHint");
    strategyHint->setWordWrap(true);
    layout->addWidget(strategyHint);

    connect(strategyGroup, &QButtonGroup::idClicked, this, [this, strategyHint](int id)
    {
        const auto strategy = static_cast<AllocationStrategy>(id);
        strategyHint->setText(strategyDescription(strategy));
        emit strategyChanged(strategy);
    });

    // Actions
    layout->addStretch(1);

    QPushButton* allocateButton = new QPushButton("Allocate");
    allocateButton->setObjectName("primaryButton");
    allocateButton->setShortcut(Qt::Key_Return);
    allocateButton->setToolTip("Allocate (Enter)");

    QPushButton* freeAllButton = new QPushButton("Free all");
    freeAllButton->setObjectName("ghostButton");

    layout->addWidget(allocateButton);
    layout->addWidget(freeAllButton);

    connect(allocateButton, &QPushButton::clicked, this, [this]()
    {
        emit allocateRequested(static_cast<std::size_t>(sizeSpin->value()));
    });

    connect(freeAllButton, &QPushButton::clicked, this, &ControlPanel::freeAllRequested);

    connect(newPoolButton, &QPushButton::clicked, this, [this]()
    {
        emit newPoolRequested(poolSizeBytes());
    });
}

std::size_t ControlPanel::poolSizeBytes() const
{
    return static_cast<std::size_t>(poolSizeSpin->value()) * 1024;
}

AllocationStrategy ControlPanel::strategy() const
{
    return static_cast<AllocationStrategy>(strategyGroup->checkedId());
}
