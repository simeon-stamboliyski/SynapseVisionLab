#pragma once
#include <QDialog>

class EEGData;

class EpochDialog : public QDialog {
public:
    explicit EpochDialog(EEGData *data, QWidget *parent = nullptr);
};
