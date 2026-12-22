#pragma once
#include "ProcessingStep.h"
#include "PythonBridge.h"

class GainStep : public ProcessingStep {
public:
    explicit GainStep(double gain) : m_gain(gain) {}
    QString name() const override { return "Gain"; }
    QString explain() const override { return "Multiplies the signal by a fixed number."; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.applyGain(i, m_gain);
    }
private:
    double m_gain;
};

class OffsetStep : public ProcessingStep {
public:
    explicit OffsetStep(double offset) : m_offset(offset) {}
    QString name() const override { return "Offset"; }
    QString explain() const override { return "Shifts the signal up or down by a fixed amount."; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.applyOffset(i, m_offset);
    }
private:
    double m_offset;
};

class NormalizeStep : public ProcessingStep {
public:
    QString name() const override { return "Normalize"; }
    QString explain() const override { return "Rescales each channel to run from 0 to 1. The µV values are lost."; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.normalizeChannel(i);
    }
};

class RemoveDCStep : public ProcessingStep {
public:
    QString name() const override { return "Remove DC"; }
    QString explain() const override { return "Centers each channel on zero."; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.removeDC(i);
    }
};

class BandpassStep : public ProcessingStep {
public:
    BandpassStep(double lowCut, double highCut) : m_low(lowCut), m_high(highCut) {}
    QString name() const override { return "Bandpass filter"; }
    QString explain() const override {
        return "Keeps only the speeds brain activity has. "
               "Slow drifts from sweat and fast noise from muscles are left out.";
    }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.applyFilter(i, m_low, m_high);
    }
private:
    double m_low, m_high;
};

class NotchStep : public ProcessingStep {
public:
    explicit NotchStep(double freq) : m_freq(freq) {}
    QString name() const override { return "Notch filter"; }
    QString explain() const override { return "Removes the hum of the power line."; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.applyNotchFilter(i, m_freq);
    }
private:
    double m_freq;
};

class MontageStep : public ProcessingStep {
public:
    explicit MontageStep(SignalProcessor::MontageType type) : m_type(type) {}
    QString name() const override { return "Montage"; }
    QString explain() const override {
        return "Changes what each channel is compared with. This can make local activity easier to see.";
    }
    void apply(EEGData &d, const QVector<int> &) const override {
        d.applyMontage(m_type);
    }
private:
    SignalProcessor::MontageType m_type;
};

class PythonStep : public ProcessingStep {
public:
    PythonStep(const QString &name, const QString &function, const QString &explain, const QVariantMap &args = {})
        : m_name(name), m_function(function), m_explain(explain), m_args(args) {}
    QString name() const override { return m_name; }
    QString explain() const override { return m_explain; }
    QString report() const override { return m_report; }
    void apply(EEGData &d, const QVector<int> &) const override {
        m_report = PythonBridge::run(m_function, d, m_args, &d).text;
    }
private:
    QString m_name, m_function, m_explain;
    QVariantMap m_args;
    mutable QString m_report;
};
