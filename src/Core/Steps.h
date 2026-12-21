#pragma once
#include "ProcessingStep.h"

class GainStep : public ProcessingStep {
public:
    explicit GainStep(double gain) : m_gain(gain) {}
    QString name() const override { return "Gain"; }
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
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.applyOffset(i, m_offset);
    }
private:
    double m_offset;
};

class NormalizeStep : public ProcessingStep {
public:
    QString name() const override { return "Normalize"; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.normalizeChannel(i);
    }
};

class RemoveDCStep : public ProcessingStep {
public:
    QString name() const override { return "Remove DC"; }
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.removeDC(i);
    }
};

class BandpassStep : public ProcessingStep {
public:
    BandpassStep(double lowCut, double highCut) : m_low(lowCut), m_high(highCut) {}
    QString name() const override { return "Bandpass filter"; }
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
    void apply(EEGData &d, const QVector<int> &ch) const override {
        for (int i : targets(d, ch)) d.applyNotchFilter(i, m_freq);
    }
private:
    double m_freq;
};

// works on all channels together, so the channel list is ignored
class MontageStep : public ProcessingStep {
public:
    explicit MontageStep(SignalProcessor::MontageType type) : m_type(type) {}
    QString name() const override { return "Montage"; }
    void apply(EEGData &d, const QVector<int> &) const override {
        d.applyMontage(m_type);
    }
private:
    SignalProcessor::MontageType m_type;
};
