#pragma once
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QTableWidget>
#include <QTextStream>

inline bool writeCsv(const QString &path, const QStringList &header, const QVector<QStringList> &rows) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QStringList(header).replaceInStrings(",", ";").join(',') << "\n";
    for (const QStringList &row : rows) out << QStringList(row).replaceInStrings(",", ";").join(',') << "\n";
    return true;
}

inline void exportTable(QWidget *parent, const QTableWidget *table, const QString &name) {
    QString path = QFileDialog::getSaveFileName(parent, "Export table", QDir::homePath() + "/" + name + ".csv",
                                                "Table (*.csv)", nullptr, QFileDialog::DontUseNativeDialog);
    if (path.isEmpty()) return;
    if (!path.endsWith(".csv")) path += ".csv";

    QStringList header;
    for (int c = 0; c < table->columnCount(); ++c) header << table->horizontalHeaderItem(c)->text();
    QVector<QStringList> rows;
    for (int r = 0; r < table->rowCount(); ++r) {
        QStringList cells;
        for (int c = 0; c < table->columnCount(); ++c) {
            const QTableWidgetItem *cell = table->item(r, c);
            cells << (cell ? cell->text() : "");
        }
        rows << cells;
    }
    if (!writeCsv(path, header, rows)) QMessageBox::warning(parent, "Export table", "Could not write " + path);
}
