#include "GridDialog.h"
#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QPushButton>
#include <QSettings>

GridStyle savedGrid() {
    QSettings settings;
    GridStyle grid;
    grid.seconds = settings.value("grid/seconds", 0.0).toDouble();
    grid.color = QColor(settings.value("grid/color").toString());
    grid.line = Qt::PenStyle(settings.value("grid/line", int(Qt::SolidLine)).toInt());
    return grid;
}

static void saveGrid(const GridStyle &grid) {
    QSettings settings;
    settings.setValue("grid/seconds", grid.seconds);
    settings.setValue("grid/color", grid.color.isValid() ? grid.color.name() : "");
    settings.setValue("grid/line", int(grid.line));
}

GridDialog::GridDialog(EEGChartView *chart, QWidget *parent) : QDialog(parent) {
    setWindowTitle("Grid");

    QDoubleSpinBox *seconds = new QDoubleSpinBox;
    seconds->setRange(0, 60);
    seconds->setSingleStep(0.1);
    seconds->setSuffix(" s");
    seconds->setSpecialValueText("Automatic");
    seconds->setValue(chart->grid().seconds);

    QComboBox *line = new QComboBox;
    line->addItem("Solid", int(Qt::SolidLine));
    line->addItem("Dashed", int(Qt::DashLine));
    line->addItem("Dotted", int(Qt::DotLine));
    line->setCurrentIndex(line->findData(int(chart->grid().line)));

    QPushButton *color = new QPushButton("Choose...");
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close | QDialogButtonBox::RestoreDefaults);

    seconds->setToolTip("Distance between the vertical lines. 0 lets the app choose");
    line->setToolTip("How the grid lines look");
    buttons->button(QDialogButtonBox::RestoreDefaults)->setToolTip("Goes back to the standard grid");
    color->setToolTip("Chooses the color of the grid lines");
    QFormLayout *layout = new QFormLayout(this);
    layout->addRow("Time between lines:", seconds);
    layout->addRow("Line:", line);
    layout->addRow("Color:", color);
    layout->addRow(buttons);

    auto change = [chart](const GridStyle &grid) {
        chart->setGrid(grid);
        saveGrid(grid);
    };
    connect(seconds, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [=](double value) {
        GridStyle grid = chart->grid();
        grid.seconds = value;
        change(grid);
    });
    connect(line, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=] {
        GridStyle grid = chart->grid();
        grid.line = Qt::PenStyle(line->currentData().toInt());
        change(grid);
    });
    connect(color, &QPushButton::clicked, this, [=] {
        GridStyle grid = chart->grid();
        QColor chosen = QColorDialog::getColor(grid.color, this, "Grid color", QColorDialog::DontUseNativeDialog);
        if (!chosen.isValid()) return;
        grid.color = chosen;
        change(grid);
    });
    connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [=] {
        seconds->setValue(0);
        line->setCurrentIndex(0);
        change(GridStyle());
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}
