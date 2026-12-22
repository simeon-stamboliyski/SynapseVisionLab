#pragma once
#include <QDialog>
#include "../Visualization/EEGChartView.h"

class GridDialog : public QDialog {
public:
    explicit GridDialog(EEGChartView *chart, QWidget *parent = nullptr);
};

GridStyle savedGrid();
