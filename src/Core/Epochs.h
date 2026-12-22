#pragma once
#include <QString>
#include <QVector>
#include <cmath>
#include <numeric>
#include "../DataModels/EEGData.h"

struct Epochs {
    double tmin = -0.2;
    double tmax = 0.8;
    double samplingRate = 0.0;
    QVector<QVector<QVector<double>>> trials;

    QVector<QVector<double>> average() const {
        if (trials.isEmpty()) return {};
        QVector<QVector<double>> avg = trials[0];
        for (int e = 1; e < trials.size(); ++e) {
            for (int c = 0; c < avg.size(); ++c) {
                for (int s = 0; s < avg[c].size(); ++s) avg[c][s] += trials[e][c][s];
            }
        }
        for (QVector<double> &ch : avg) {
            for (double &v : ch) v /= trials.size();
        }
        return avg;
    }
};

inline bool touchesBad(const EEGData &data, double start, double end) {
    for (const EEGEvent &ev : data.events()) {
        if (!ev.label.startsWith("BAD", Qt::CaseInsensitive)) continue;
        if (ev.onset < end && ev.onset + ev.duration > start) return true;
    }
    return false;
}

inline Epochs extractEpochs(const EEGData &data, const QString &label,
                            double tmin = -0.2, double tmax = 0.8, bool baseline = true) {
    Epochs ep;
    ep.tmin = tmin;
    ep.tmax = tmax;
    if (data.isEmpty()) return ep;
    ep.samplingRate = data.channel(0).samplingRate;
    int first = std::lround(tmin * ep.samplingRate);
    int last = std::lround(tmax * ep.samplingRate);
    int length = data.channel(0).data.size();

    for (const EEGEvent &ev : data.events()) {
        if (ev.label != label) continue;
        int onset = std::lround(ev.onset * ep.samplingRate);
        if (onset + first < 0 || onset + last >= length) continue;
        if (touchesBad(data, ev.onset + tmin, ev.onset + tmax)) continue;
        QVector<QVector<double>> trial;
        for (const EEGChannel &ch : data.channels()) {
            QVector<double> seg = ch.data.mid(onset + first, last - first + 1);
            if (baseline && first < 0) {
                double mean = std::accumulate(seg.begin(), seg.begin() - first + 1, 0.0) / (-first + 1);
                for (double &v : seg) v -= mean;
            }
            trial.append(seg);
        }
        ep.trials.append(trial);
    }
    return ep;
}
