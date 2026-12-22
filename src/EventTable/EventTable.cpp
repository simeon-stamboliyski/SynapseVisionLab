#include "EventTable.h"
#include "../DataModels/EEGData.h"
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

EventTable::EventTable(EEGData *data, QWidget *parent) : QWidget(parent), m_data(data) {
    m_table = new QTableWidget(0, 3, this);
    m_table->setHorizontalHeaderLabels({"Time (s)", "Duration (s)", "Name"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);

    QPushButton *addButton = new QPushButton("Add");
    QPushButton *deleteButton = new QPushButton("Delete");
    m_table->setToolTip("Click an event to go to it. Double-click a cell to change it");
    addButton->setToolTip("Adds an event at the start of the visible part");
    deleteButton->setToolTip("Deletes the selected event");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addWidget(deleteButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(buttons);

    connect(m_data, &EEGData::dataChanged, this, &EventTable::refresh);
    connect(m_data, &EEGData::eventsChanged, this, &EventTable::refresh, Qt::QueuedConnection);
    connect(m_table, &QTableWidget::cellChanged, this, &EventTable::onCellChanged);
    connect(m_table, &QTableWidget::cellClicked, this, [this](int row) {
        if (row < m_data->events().size()) emit eventClicked(m_data->events()[row].onset);
    });
    connect(addButton, &QPushButton::clicked, this, &EventTable::addRequested);
    connect(deleteButton, &QPushButton::clicked, this, [this] {
        if (m_table->currentRow() >= 0) m_data->removeEvent(m_table->currentRow());
    });
}

void EventTable::refresh() {
    QSignalBlocker block(m_table);
    m_table->setRowCount(m_data->events().size());
    for (int i = 0; i < m_data->events().size(); ++i) {
        const EEGEvent &ev = m_data->events()[i];
        m_table->setItem(i, 0, new QTableWidgetItem(QString::number(ev.onset, 'f', 2)));
        m_table->setItem(i, 1, new QTableWidgetItem(QString::number(ev.duration, 'f', 2)));
        m_table->setItem(i, 2, new QTableWidgetItem(ev.label));
    }
}

void EventTable::onCellChanged(int row, int column) {
    EEGEvent ev = m_data->events()[row];
    QString text = m_table->item(row, column)->text();
    if (column == 0) ev.onset = text.toDouble();
    else if (column == 1) ev.duration = text.toDouble();
    else ev.label = text;
    m_data->updateEvent(row, ev);
}
