#pragma once
#include <QFile>
#include <QStringList>
#include <memory>
#include <vector>
#include "Montages.h"
#include "SegmentSteps.h"
#include "Steps.h"

using StepList = std::vector<std::unique_ptr<ProcessingStep>>;

struct PythonStepInfo {
    const char *key, *title, *function;
    const char *argument;
    double standard;
    const char *explain;
};

static const PythonStepInfo pythonSteps[] = {
    {"badchannels", "Repair bad channels", "cleaning.repair_channels", "", 0,
     "Finds electrodes that were loose or noisy and rebuilds them from their neighbours."},
    {"ica", "Remove blinks, muscle and heartbeat", "cleaning.remove_artifacts", "", 0,
     "Splits the recording into separate sources (ICA), recognizes the ones that are not brain activity "
     "and takes them out."},
    {"asr", "Repair short bursts", "cleaning.remove_bursts", "cutoff", 20,
     "Learns what calm data looks like in this recording, then repairs moments that stand far out, "
     "such as movement (ASR)."},
    {"markartifacts", "Mark artifacts", "cleaning.mark_artifacts", "", 0,
     "Marks blinks, muscle, electrode pops, clipping and movement on the chart. Nothing is removed."},
    {"resample", "Change sampling rate", "cleaning.resample", "rate", 250,
     "Changes how many samples there are per second. Fewer samples make the file smaller and faster to work with."},
    {"drift", "Remove slow drift", "cleaning.remove_drift", "cutoff", 0.5,
     "Straightens a baseline that wanders up and down, for example from sweat."},
    {"wavelet", "Wavelet denoising", "cleaning.wavelet_denoise", "strength", 1,
     "Removes small random noise and leaves sharp shapes in place. A higher number removes more."},
    {"pca", "PCA noise reduction", "cleaning.reduce_pca", "keep", 99,
     "Keeps the patterns the channels share, up to this percentage of the signal, and drops the rest."},
    {"rest", "REST reference", "cleaning.rest_reference", "", 0,
     "Estimates what the signal would look like compared with a neutral point far away from the head."}};

inline ProcessingStep *makePythonStep(const QString &key, double number) {
    for (const PythonStepInfo &info : pythonSteps) {
        if (key != info.key) continue;
        QVariantMap args;
        if (*info.argument) args[info.argument] = number > 0 ? number : info.standard;
        return new PythonStep(info.title, info.function, info.explain, args);
    }
    return nullptr;
}

inline ProcessingStep *makeScriptStep(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return nullptr;
    return new PythonStep("Script " + path, "script.run_script", "Runs your own Python script.",
                          {{"code", QString::fromUtf8(file.readAll())}});
}

inline ProcessingStep *makeStep(const QString &text) {
    QString key = text.section(':', 0, 0).toLower();
    QString value = text.section(':', 1);
    double first = value.section(':', 0, 0).toDouble();
    double second = value.section(':', 1, 1).toDouble();

    if (key == "gain") return new GainStep(first);
    if (key == "offset") return new OffsetStep(first);
    if (key == "normalize") return new NormalizeStep;
    if (key == "removedc") return new RemoveDCStep;
    if (key == "bandpass") return new BandpassStep(first, second);
    if (key == "notch") return new NotchStep(first);
    if (key == "avgref") return new MontageStep(SignalProcessor::MontageAverageReference);
    if (key == "bipolar") return new MontageStep(SignalProcessor::MontageBipolar);
    if (key == "laplacian") return new MontageStep(SignalProcessor::MontageLaplacian);
    if (key == "montage" && !value.isEmpty()) return new PairMontageStep(value);
    if (key == "reference" && !value.isEmpty()) return new ReferenceStep(value);
    if (key == "cutbad") return new CutBadStep;
    if (key == "fillbad") return new FillBadStep;
    if (key == "script") return makeScriptStep(value);
    return makePythonStep(key, first);
}

inline StepList parseSteps(const QString &text) {
    StepList steps;
    for (const QString &item : text.split(',', Qt::SkipEmptyParts)) {
        ProcessingStep *step = makeStep(item.trimmed());
        if (!step) return {};
        steps.emplace_back(step);
    }
    return steps;
}
