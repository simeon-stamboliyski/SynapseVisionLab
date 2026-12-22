#include "LslStream.h"
#include "../DataModels/EEGData.h"

#ifndef SVL_LSL

struct LslStream::Streams {};
LslStream::LslStream(QObject *parent) : QObject(parent) {}
LslStream::~LslStream() = default;
bool LslStream::available() { return false; }
QStringList LslStream::find() { return {}; }
void LslStream::start(int, EEGData *) {}
void LslStream::stop() {}
void LslStream::timerEvent(QTimerEvent *) {}
void LslStream::readSignal() {}
void LslStream::readMarkers() {}

#else

#include "ImpedanceStream.h"

struct LslStream::Streams {
    std::vector<lsl::stream_info> foundSignals, foundMarkers;

    std::unique_ptr<lsl::stream_inlet> signal;
    std::vector<std::unique_ptr<lsl::stream_inlet>> markers;
    double startTime = 0.0;
    QVector<EEGEvent> waiting;
};

LslStream::LslStream(QObject *parent) : QObject(parent), m_streams(new Streams) {}
LslStream::~LslStream() = default;
bool LslStream::available() { return true; }

static QString describe(const lsl::stream_info &stream) {
    return QString("%1 (%2, %3 channels, %4 Hz)")
        .arg(QString::fromStdString(stream.name()), QString::fromStdString(stream.type()))
        .arg(stream.channel_count())
        .arg(stream.nominal_srate());
}

QStringList LslStream::find() {
    m_streams->foundSignals.clear();
    m_streams->foundMarkers.clear();
    QStringList names;
    for (const lsl::stream_info &stream : lsl::resolve_streams(2.0)) {
        if (stream.channel_format() == lsl::cf_string) {
            m_streams->foundMarkers.push_back(stream);
        } else if (stream.nominal_srate() > 0 && !isImpedance(stream)) {
            m_streams->foundSignals.push_back(stream);
            names << describe(stream);
        }
    }
    return names;
}

static QString shortUnit(QString unit) {
    unit = unit.toLower();
    if (unit.startsWith("milli") || unit == "mv") return "mV";
    if (unit == "volts" || unit == "v") return "V";
    return "uV";
}

static void addChannels(lsl::stream_info info, EEGData *data) {
    lsl::xml_element details = info.desc().child("channels").child("channel");
    for (int i = 0; i < info.channel_count(); ++i) {
        EEGChannel channel;
        channel.label = QString::fromUtf8(details.child_value("label"));
        if (channel.label.isEmpty()) channel.label = QString("CH%1").arg(i + 1);
        channel.unit = shortUnit(details.child_value("unit"));
        channel.samplingRate = info.nominal_srate();
        data->addChannel(channel);
        details = details.next_sibling("channel");
    }
}

void LslStream::start(int index, EEGData *data) {
    m_streams->signal.reset(new lsl::stream_inlet(m_streams->foundSignals[index], 360, 0, false));
    m_streams->signal->set_postprocessing(lsl::post_clocksync | lsl::post_dejitter);
    lsl::stream_info info = m_streams->signal->info(5.0);
    m_streams->signal->open_stream(5.0);

    m_streams->markers.clear();
    for (const lsl::stream_info &found : m_streams->foundMarkers) {
        m_streams->markers.emplace_back(new lsl::stream_inlet(found));
        m_streams->markers.back()->set_postprocessing(lsl::post_clocksync);
        m_streams->markers.back()->open_stream(5.0);
    }
    m_streams->startTime = 0.0;
    m_streams->waiting.clear();

    data->clear();
    addChannels(info, data);
    m_data = data;
    m_timer = startTimer(200);
}

void LslStream::stop() {
    if (!m_timer) return;
    killTimer(m_timer);
    m_timer = 0;
    m_streams->signal.reset();
    m_streams->markers.clear();
}

void LslStream::readSignal() {
    std::vector<std::vector<double>> samples;
    std::vector<double> times;
    m_streams->signal->pull_chunk(samples, times);
    if (m_streams->signal->get_channel_count() != m_data->channelCount())
        throw std::runtime_error("the recording was changed");
    if (samples.empty()) return;

    if (m_streams->startTime == 0.0) m_streams->startTime = times.front();
    for (const std::vector<double> &sample : samples) {
        for (int c = 0; c < m_data->channelCount(); ++c) m_data->channel(c).data.append(sample[c]);
    }
    emit updated();
}

void LslStream::readMarkers() {
    for (const auto &inlet : m_streams->markers) {
        std::vector<std::string> marker;
        while (double time = inlet->pull_sample(marker, 0.0))
            m_streams->waiting.append({time, 0.0, QString::fromStdString(marker[0])});
    }
    if (m_streams->startTime == 0.0 || m_streams->waiting.isEmpty()) return;
    for (EEGEvent event : m_streams->waiting) {
        event.onset -= m_streams->startTime;
        if (event.onset >= 0.0) m_data->addEvent(event);
    }
    m_streams->waiting.clear();
    emit m_data->eventsChanged();
}

void LslStream::timerEvent(QTimerEvent *) {
    try {
        readSignal();
        readMarkers();
    } catch (const std::exception &e) {
        stop();
        emit stopped(e.what());
    }
}

#endif
