#pragma once
#include <QDialog>

class EEGData;
class QTableWidget;

class ChannelDialog : public QDialog {
public:
    explicit ChannelDialog(EEGData *data, QWidget *parent = nullptr);

private:
    void fillTable();
    void setColor(int row, const QString &color);
    void onCellDoubleClicked(int row, int column);
    void groupSelected();
    void groupByHeadRegion();
    void save();

    EEGData *m_data;
    QTableWidget *m_table;
};
