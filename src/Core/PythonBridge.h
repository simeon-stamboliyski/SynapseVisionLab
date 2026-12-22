#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

class EEGData;

namespace PythonBridge {

struct Result {
    QString text;
    QByteArray png;
    QStringList header;
    QVector<QStringList> rows;
    bool changed = false;
};

bool available();

bool loadFile(const QString &filePath, EEGData &data);

Result run(const QString &function, const EEGData &data, const QVariantMap &args = {}, EEGData *out = nullptr);

}
