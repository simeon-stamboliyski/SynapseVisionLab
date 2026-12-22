#pragma once
#include <algorithm>
#include "ProcessingStep.h"

inline bool isBadSegment(const EEGEvent &event) {
    return event.duration > 0 && event.label.startsWith("BAD", Qt::CaseInsensitive);
}

struct TimeSpan {
    double start, end;
};

inline QVector<TimeSpan> badSpans(const EEGData &data) {
    QVector<TimeSpan> all;
    for (const EEGEvent &ev : data.events()) {
        if (isBadSegment(ev)) all.append({qMax(0.0, ev.onset), ev.onset + ev.duration});
    }
    std::sort(all.begin(), all.end(), [](const TimeSpan &a, const TimeSpan &b) { return a.start < b.start; });

    QVector<TimeSpan> joined;
    for (const TimeSpan &span : all) {
        if (joined.isEmpty() || span.start > joined.last().end) joined.append(span);
        else joined.last().end = qMax(joined.last().end, span.end);
    }
    return joined;
}

inline QVector<EEGEvent> withoutBadSegments(const QVector<EEGEvent> &events) {
    QVector<EEGEvent> kept;
    for (const EEGEvent &ev : events) {
        if (!isBadSegment(ev)) kept.append(ev);
    }
    return kept;
}

class CutBadStep : public ProcessingStep {
public:
    QString name() const override { return "Cut out bad segments"; }
    QString explain() const override { return "Removes the segments marked BAD. The recording gets shorter."; }
    QString report() const override { return m_report; }

    void apply(EEGData &d, const QVector<int> &) const override {
        const QVector<TimeSpan> spans = badSpans(d);
        for (int c = 0; c < d.channelCount(); ++c) cutChannel(d.channel(c), spans);

        QVector<EEGEvent> events;
        for (EEGEvent ev : withoutBadSegments(d.events())) {
            if (moveEvent(ev, spans)) events.append(ev);
        }
        double removed = 0.0;
        for (const TimeSpan &span : spans) {
            events.append({span.start - removed, 0.0, "BAD boundary"});
            removed += span.end - span.start;
        }
        d.setEvents(events);
        m_report = QString("Cut out %1 segments, %2 s in total.").arg(spans.size()).arg(removed, 0, 'f', 1);
    }

private:
    static void cutChannel(EEGChannel &channel, const QVector<TimeSpan> &spans) {
        for (int i = spans.size() - 1; i >= 0; --i) {
            int first = qMin(qRound(spans[i].start * channel.samplingRate), channel.data.size());
            int last = qMin(qRound(spans[i].end * channel.samplingRate), channel.data.size());
            channel.data.remove(first, last - first);
        }
    }

    static bool moveEvent(EEGEvent &event, const QVector<TimeSpan> &spans) {
        double removed = 0.0;
        for (const TimeSpan &span : spans) {
            if (event.onset >= span.start && event.onset < span.end) return false;
            if (event.onset >= span.end) removed += span.end - span.start;
        }
        event.onset -= removed;
        return true;
    }

    mutable QString m_report;
};

class FillBadStep : public ProcessingStep {
public:
    QString name() const override { return "Fill in bad segments"; }
    QString explain() const override {
        return "Replaces the segments marked BAD with a straight line. The recording keeps its length.";
    }
    QString report() const override { return m_report; }

    void apply(EEGData &d, const QVector<int> &) const override {
        const QVector<TimeSpan> spans = badSpans(d);
        for (int c = 0; c < d.channelCount(); ++c) {
            for (const TimeSpan &span : spans) fillChannel(d.channel(c), span);
        }
        d.setEvents(withoutBadSegments(d.events()));
        m_report = QString("Filled in %1 segments.").arg(spans.size());
    }

private:
    static void fillChannel(EEGChannel &channel, const TimeSpan &span) {
        QVector<double> &data = channel.data;
        int before = qRound(span.start * channel.samplingRate) - 1;
        int after = qRound(span.end * channel.samplingRate);
        if (before >= data.size() - 1) return;
        double from = before >= 0 ? data[before] : data.value(after, 0.0);
        double to = after < data.size() ? data[after] : from;
        for (int i = qMax(0, before + 1); i < qMin(after, data.size()); ++i)
            data[i] = from + (to - from) * (i - before) / (after - before);
    }

    mutable QString m_report;
};
