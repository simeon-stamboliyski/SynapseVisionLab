#pragma once
#include <QWidget>

class QTableWidget;
class EEGData;

class EventTable : public QWidget {
    Q_OBJECT

public:
    explicit EventTable(EEGData *data, QWidget *parent = nullptr);

signals:
    void eventClicked(double onset);
    void addRequested();

private:
    void refresh();
    void onCellChanged(int row, int column);

    EEGData *m_data;
    QTableWidget *m_table;
};
