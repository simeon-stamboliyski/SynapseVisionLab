#pragma once
#include <QObject>
#include <QVector>
#include <QString>
#include <QDateTime>
#include "../Utils/SignalProcessor.h"

struct EEGChannel {
    QString label;
    QString unit;
    double physicalMin = -1000.0;
    double physicalMax = 1000.0;
    double digitalMin = -32768.0;
    double digitalMax = 32767.0;
    double samplingRate = 250.0; // Hz
    QVector<double> data;
    QString group;
    QString color;
    QString note;

    double duration() const {
        return data.size() / samplingRate;
    }

    int sampleCount() const {
        return data.size();
    }
};

struct EEGEvent {
    double onset = 0.0;
    double duration = 0.0;
    QString label;
};

class EEGData : public QObject {
    Q_OBJECT

public:
    explicit EEGData(QObject *parent = nullptr);
    ~EEGData();

    // File operations (now delegates to EEGFileHandler)
    bool loadFromFile(const QString &filePath);
    bool saveToFile(const QString &filePath);
    void clear();

    EEGData* clone() const {
        EEGData *newData = new EEGData();
        newData->m_patientInfo = this->m_patientInfo;
        newData->m_recordingInfo = this->m_recordingInfo;
        newData->m_startDateTime = this->m_startDateTime;
        newData->m_events = this->m_events;
        
        // Deep copy channels
        for (const EEGChannel &ch : m_channels) {
            EEGChannel newChannel;
            newChannel.label = ch.label;
            newChannel.unit = ch.unit;
            newChannel.samplingRate = ch.samplingRate;
            newChannel.physicalMin = ch.physicalMin;
            newChannel.physicalMax = ch.physicalMax;
            newChannel.digitalMin = ch.digitalMin;
            newChannel.digitalMax = ch.digitalMax;
            newChannel.data = ch.data;  // QVector copies its data
            newChannel.group = ch.group;
            newChannel.color = ch.color;
            newChannel.note = ch.note;
            newData->m_channels.append(newChannel);
        }
        
        return newData;
    }
    
    // Copy data from another EEGData object
    void copyFrom(const EEGData *other) {
        if (!other) return;
        
        int countBefore = m_channels.size();
        clear();
        m_patientInfo = other->m_patientInfo;
        m_recordingInfo = other->m_recordingInfo;
        m_startDateTime = other->m_startDateTime;
        m_events = other->m_events;
        
        for (const EEGChannel &ch : other->m_channels) {
            EEGChannel newChannel;
            newChannel.label = ch.label;
            newChannel.unit = ch.unit;
            newChannel.samplingRate = ch.samplingRate;
            newChannel.physicalMin = ch.physicalMin;
            newChannel.physicalMax = ch.physicalMax;
            newChannel.digitalMin = ch.digitalMin;
            newChannel.digitalMax = ch.digitalMax;
            newChannel.data = ch.data;
            newChannel.group = ch.group;
            newChannel.color = ch.color;
            newChannel.note = ch.note;
            m_channels.append(newChannel);
        }
        
        emit dataChanged();
        if (m_channels.size() != countBefore) emit channelCountChanged(m_channels.size());
    }

    // Data manipulation
    void addChannel(const EEGChannel &channel);
    void normalizeChannel(int channelIndex);
    void applyGain(int channelIndex, double gain);
    void applyOffset(int channelIndex, double offset);
    void applyFilter(int channelIndex, double lowCut, double highCut) {
        if (channelIndex < 0 || channelIndex >= m_channels.size()) return;
        SignalProcessor::bandpassFilter(m_channels[channelIndex].data, 
                                        m_channels[channelIndex].samplingRate, 
                                        lowCut, highCut);
        emit dataChanged();
    }
    void removeDC(int channelIndex);

    // Data access
    const QVector<EEGChannel>& channels() const { return m_channels; }
    EEGChannel& channel(int index) { return m_channels[index]; }
    const EEGChannel& channel(int index) const { return m_channels[index]; }
    
    int channelCount() const { return m_channels.size(); }
    const QVector<EEGEvent>& events() const { return m_events; }
    void addEvent(const EEGEvent &event, bool notify = false) {
        m_events.append(event);
        if (notify) emit eventsChanged();
    }
    void removeEvent(int index) {
        m_events.remove(index);
        emit eventsChanged();
    }
    void updateEvent(int index, const EEGEvent &event) {
        m_events[index] = event;
        emit eventsChanged();
    }
    void setEvents(const QVector<EEGEvent> &events) {
        m_events = events;
        emit eventsChanged();
    }
    void setChannels(const QVector<EEGChannel> &channels) {
        m_channels = channels;
        emit dataChanged();
        emit channelCountChanged(m_channels.size());
    }
    bool isEmpty() const { return m_channels.isEmpty(); }
    
    double maxSamplingRate() const;
    double duration() const;

    // Statistics
    QVector<double> channelMeans() const;
    QVector<double> channelStdDevs() const;

    QString fileName() const { return m_fileName; }
    void setFileName(const QString &name) { m_fileName = name; }

    // Metadata
    QString patientInfo() const { return m_patientInfo; }
    void setPatientInfo(const QString &info) { m_patientInfo = info; }
    
    QString recordingInfo() const { return m_recordingInfo; }
    void setRecordingInfo(const QString &info) { m_recordingInfo = info; }
    
    QDateTime startDateTime() const { return m_startDateTime; }
    void setStartDateTime(const QDateTime &dt) { m_startDateTime = dt; }

    void applyMontage(SignalProcessor::MontageType montage) {
        // Collect all channel data
        QVector<QVector<double>> allData;
        QVector<QString> labels;
        QVector<double> samplingRates;

        for (const auto &ch : m_channels) {
            allData.append(ch.data);
            labels.append(ch.label);
            samplingRates.append(ch.samplingRate);
        }

        
        // Apply montage
        SignalProcessor::applyMontage(allData, labels, montage);
        
        // Update channels
        QString unit = m_channels.isEmpty() ? QString() : m_channels[0].unit;
        const QVector<EEGChannel> before = m_channels;
        m_channels.clear();
        for (int i = 0; i < allData.size(); ++i) {
            EEGChannel ch;
            ch.data = allData[i];
            ch.label = labels[i];
            ch.unit = unit;
            ch.samplingRate = samplingRates[i % samplingRates.size()]; 
            if (i < before.size() && before[i].label == ch.label) {
                ch.group = before[i].group;
                ch.color = before[i].color;
                ch.note = before[i].note;
            }
            m_channels.append(ch);
        }
        emit dataChanged();
        emit channelCountChanged(m_channels.size());
    }

    void applyNotchFilter(int channelIndex, double notchFreq);
signals:
    void dataChanged();
    void channelAdded(int index);
    void channelCountChanged(int newCount);
    void eventsChanged();

private:
    QVector<EEGChannel> m_channels;
    QString m_patientInfo;
    QString m_recordingInfo;
    QDateTime m_startDateTime;
    QString m_fileName;
    QVector<EEGEvent> m_events;
};