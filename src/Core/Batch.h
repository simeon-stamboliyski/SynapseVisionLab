#pragma once
#include <QDir>
#include <QFileInfo>
#include "../FileHandlers/EEGFileHandler.h"
#include "StepParser.h"

struct BatchResult {
    QString file;
    bool ok = false;
    QString error;
};

inline BatchResult processFile(const QString &path, const QString &outPath, const StepList &steps) {
    BatchResult result;
    result.file = QFileInfo(path).fileName();
    EEGData data;
    if (!data.loadFromFile(path)) {
        result.error = "could not be read";
        return result;
    }
    try {
        for (const auto &step : steps) step->apply(data, {});
        result.ok = data.saveToFile(outPath);
        if (!result.ok) result.error = "could not be saved";
    } catch (const std::exception &e) {
        result.error = e.what();
    }
    return result;
}

inline QVector<BatchResult> runBatch(const QString &inDir, const QString &outDir, const StepList &steps) {
    QVector<BatchResult> results;
    QStringList used;
    QDir().mkpath(outDir);
    for (const QFileInfo &file : QDir(inDir).entryInfoList(EEGFileHandler::filePatterns(), QDir::Files, QDir::Name)) {
        QString name = file.fileName().section('.', 0, 0);
        if (used.contains(name)) name += "_" + file.suffix();
        used << name;
        results << processFile(file.filePath(), QDir(outDir).filePath(name + "_processed.edf"), steps);
    }
    return results;
}
