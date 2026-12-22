#pragma once
#include <stdexcept>
#include "ProcessingStep.h"

inline QString montagePairs(const QString &name) {
    if (name == "transverse")
        return "Fp1-Fp2 F7-F3 F3-Fz Fz-F4 F4-F8 T7-C3 C3-Cz Cz-C4 C4-T8 P7-P3 P3-Pz Pz-P4 P4-P8 O1-O2";
    if (name == "circle")
        return "Fp1-F7 F7-T7 T7-P7 P7-O1 O1-O2 O2-P8 P8-T8 T8-F8 F8-Fp2 Fp2-Fp1";
    return name;
}

inline int findElectrode(const EEGData &data, const QString &name) {
    static const QStringList oldNames = {"T3", "T4", "T5", "T6"};
    static const QStringList newNames = {"T7", "T8", "P7", "P8"};
    for (int i = 0; i < data.channelCount(); ++i) {
        QString label = data.channel(i).label;
        if (label.startsWith("EEG ")) label = label.mid(4).section('-', 0, 0);
        if (sameElectrode(label, name)) return i;
        int old = oldNames.indexOf(label.trimmed().toUpper());
        if (old >= 0 && newNames[old] == name.toUpper()) return i;
    }
    return -1;
}

class PairMontageStep : public ProcessingStep {
public:
    explicit PairMontageStep(const QString &pairs) : m_pairs(montagePairs(pairs)) {}
    QString name() const override { return "Pair montage"; }
    QString explain() const override { return "Shows the difference between pairs of electrodes: " + m_pairs + "."; }
    QString report() const override { return m_report; }

    void apply(EEGData &d, const QVector<int> &) const override {
        QVector<EEGChannel> channels;
        QStringList missing;
        for (const QString &pair : m_pairs.split(' ', Qt::SkipEmptyParts)) {
            int first = findElectrode(d, pair.section('-', 0, 0));
            int second = findElectrode(d, pair.section('-', 1));
            if (first < 0 || second < 0) missing << pair;
            else channels.append(difference(d.channel(first), d.channel(second), pair));
        }
        if (channels.isEmpty())
            throw std::runtime_error("None of these pairs are in the recording: " + m_pairs.toStdString());
        d.setChannels(channels);
        m_report = QString("Made %1 channels.").arg(channels.size());
        if (!missing.isEmpty()) m_report += " Not in this recording: " + missing.join(", ") + ".";
    }

private:
    static EEGChannel difference(const EEGChannel &first, const EEGChannel &second, const QString &label) {
        if (first.samplingRate != second.samplingRate)
            throw std::runtime_error("The electrodes of " + label.toStdString() + " have different sampling rates.");
        EEGChannel result = first;
        result.label = label;
        int length = qMin(first.data.size(), second.data.size());
        result.data.resize(length);
        for (int i = 0; i < length; ++i) result.data[i] = first.data[i] - second.data[i];
        return result;
    }

    QString m_pairs;
    mutable QString m_report;
};

class ReferenceStep : public ProcessingStep {
public:
    explicit ReferenceStep(const QString &electrodes) : m_electrodes(electrodes) {}
    QString name() const override { return "Reference to " + m_electrodes; }
    QString explain() const override { return "Compares every channel with " + m_electrodes + "."; }

    void apply(EEGData &d, const QVector<int> &) const override {
        QVector<int> references;
        for (const QString &name : m_electrodes.split('+')) {
            int index = findElectrode(d, name);
            if (index < 0)
                throw std::runtime_error("This recording has no electrode called " + name.toStdString() + ".");
            references.append(index);
        }
        const QVector<double> reference = average(d, references);
        for (int c = 0; c < d.channelCount(); ++c) {
            QVector<double> &data = d.channel(c).data;
            if (data.size() != reference.size()) continue;
            for (int i = 0; i < data.size(); ++i) data[i] -= reference[i];
        }
    }

private:
    static QVector<double> average(const EEGData &d, const QVector<int> &channels) {
        QVector<double> sum(d.channel(channels[0]).data.size(), 0.0);
        for (int c : channels) {
            const QVector<double> &data = d.channel(c).data;
            for (int i = 0; i < qMin(sum.size(), data.size()); ++i) sum[i] += data[i] / channels.size();
        }
        return sum;
    }

    QString m_electrodes;
};
