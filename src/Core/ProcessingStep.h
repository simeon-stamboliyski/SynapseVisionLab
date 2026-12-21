#pragma once
#include <QString>
#include <QVector>
#include "../DataModels/EEGData.h"

class ProcessingStep {
public:
    virtual ~ProcessingStep() = default;
    virtual QString name() const = 0;
    // empty list = all channels
    virtual void apply(EEGData &data, const QVector<int> &channels) const = 0;

protected:
    static QVector<int> targets(const EEGData &d, const QVector<int> &ch) {
        if (!ch.isEmpty()) return ch;
        QVector<int> all;
        for (int i = 0; i < d.channelCount(); ++i) all << i;
        return all;
    }
};
