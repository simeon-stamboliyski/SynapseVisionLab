#pragma once
#include <QStringList>

class EEGData;

namespace EEGFileHandler {
    bool loadFile(const QString &filePath, EEGData &data);
    bool saveFile(const QString &filePath, const EEGData &data);

    inline QStringList filePatterns() {
        return {"*.edf", "*.bdf", "*.vhdr", "*.set", "*.fif", "*.fif.gz", "*.xdf", "*.csv"};
    }
}
