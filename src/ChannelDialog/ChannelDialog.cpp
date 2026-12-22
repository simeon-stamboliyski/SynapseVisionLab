#include "ChannelDialog.h"
#include "../DataModels/EEGData.h"
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

enum Column { NameColumn, GroupColumn, ColorColumn, NoteColumn };

ChannelDialog::ChannelDialog(EEGData *data, QWidget *parent) : QDialog(parent), m_data(data) {
    setWindowTitle("Channels");
    resize(700, 600);

    m_table = new QTableWidget(data->channelCount(), 4);
    m_table->setHorizontalHeaderLabels({"Name", "Group", "Color", "Note"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    fillTable();
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &ChannelDialog::onCellDoubleClicked);

    QPushButton *groupButton = new QPushButton("Group selected...");
    QPushButton *regionButton = new QPushButton("Group by head region");
    connect(groupButton, &QPushButton::clicked, this, &ChannelDialog::groupSelected);
    connect(regionButton, &QPushButton::clicked, this, &ChannelDialog::groupByHeadRegion);
    m_table->setToolTip("Double-click a cell to change it. Colors go to every selected channel");
    groupButton->setToolTip("Puts the selected channels in one group");
    regionButton->setToolTip("Fills in frontal, central, temporal and so on from the channel names");
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &ChannelDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QHBoxLayout *bottom = new QHBoxLayout;
    bottom->addWidget(groupButton);
    bottom->addWidget(regionButton);
    bottom->addStretch();
    bottom->addWidget(buttons);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Double-click a cell to change it. All of this is kept when you save the recording."));
    layout->addWidget(m_table);
    layout->addLayout(bottom);
}

void ChannelDialog::fillTable() {
    for (int row = 0; row < m_data->channelCount(); ++row) {
        const EEGChannel &channel = m_data->channel(row);
        m_table->setItem(row, NameColumn, new QTableWidgetItem(channel.label));
        m_table->setItem(row, GroupColumn, new QTableWidgetItem(channel.group));
        m_table->setItem(row, ColorColumn, new QTableWidgetItem);
        m_table->setItem(row, NoteColumn, new QTableWidgetItem(channel.note));
        m_table->item(row, ColorColumn)->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
        setColor(row, channel.color);
    }
}

void ChannelDialog::setColor(int row, const QString &color) {
    QTableWidgetItem *cell = m_table->item(row, ColorColumn);
    cell->setData(Qt::UserRole, color);
    cell->setText(color.isEmpty() ? "Automatic" : "");
    cell->setBackground(color.isEmpty() ? QBrush() : QBrush(QColor(color)));
}

void ChannelDialog::onCellDoubleClicked(int row, int column) {
    if (column != ColorColumn) return;
    QColor current(m_table->item(row, ColorColumn)->data(Qt::UserRole).toString());
    QColor chosen = QColorDialog::getColor(current, this, "Channel color (Cancel = automatic)",
                                           QColorDialog::DontUseNativeDialog);
    QString color = chosen.isValid() ? chosen.name() : "";
    setColor(row, color);
    for (const QModelIndex &index : m_table->selectionModel()->selectedRows()) setColor(index.row(), color);
}

void ChannelDialog::groupSelected() {
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, "Channels", "Select the channels of the group first.");
        return;
    }
    bool ok = false;
    QString name = QInputDialog::getText(this, "Group channels", "Name of the group:", QLineEdit::Normal, "", &ok);
    if (!ok) return;
    for (const QModelIndex &index : rows) m_table->item(index.row(), GroupColumn)->setText(name.trimmed());
}

void ChannelDialog::groupByHeadRegion() {
    for (int row = 0; row < m_table->rowCount(); ++row) {
        m_table->item(row, GroupColumn)->setText(headRegion(m_table->item(row, NameColumn)->text()));
    }
}

void ChannelDialog::save() {
    QStringList names;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        QString name = m_table->item(row, NameColumn)->text().trimmed();
        if (name.isEmpty() || names.contains(name)) {
            QString problem = "Every channel needs its own name. Check row " + QString::number(row + 1);
            QMessageBox::warning(this, "Channels", problem);
            return;
        }
        names << name;
    }
    for (int row = 0; row < m_table->rowCount(); ++row) {
        EEGChannel &channel = m_data->channel(row);
        channel.label = names[row];
        channel.group = m_table->item(row, GroupColumn)->text().trimmed();
        channel.color = m_table->item(row, ColorColumn)->data(Qt::UserRole).toString();
        channel.note = m_table->item(row, NoteColumn)->text().trimmed();
    }
    emit m_data->dataChanged();
    accept();
}
