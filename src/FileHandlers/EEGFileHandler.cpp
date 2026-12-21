#include "EEGFileHandler.h"
#include "../DataModels/EEGData.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDebug>
#include <QDateTime>
#include <QDataStream>     
#include <QString>
#include <QSysInfo>
#include <QRegularExpression>
#include <cmath>
#include <algorithm> 
#include <numeric>

namespace EEGFileHandler {

static bool loadEDF(const QString &filePath, EEGData &data);
static bool loadCSV(const QString &filePath, EEGData &data);

// EDF+ annotations: "+onset<21>duration<20>label<20><0>"
static void readAnnotations(const QVector<short> &raw, EEGData &data) {
    QByteArray bytes;
    for (short s : raw) { bytes.append(char(s & 0xFF)); bytes.append(char((s >> 8) & 0xFF)); }
    for (const QByteArray &tal : bytes.split('\0')) {
        QList<QByteArray> parts = tal.split('\x14');
        if (parts.size() < 2) continue;
        QList<QByteArray> time = parts[0].split('\x15');
        double onset = time[0].toDouble();
        double duration = time.size() > 1 ? time[1].toDouble() : 0.0;
        for (int i = 1; i < parts.size(); ++i)
            if (!parts[i].isEmpty()) data.addEvent({onset, duration, QString::fromUtf8(parts[i])});
    }
}
static bool saveEDF(const QString &filePath, const EEGData &data);
static bool saveCSV(const QString &filePath, const EEGData &data);

bool loadFile(const QString &filePath, EEGData &data) {
    QString ext = QFileInfo(filePath).suffix().toLower();
    
    if (ext == "edf") return loadEDF(filePath, data);
    if (ext == "csv" || ext == "txt" || ext == "dat") return loadCSV(filePath, data);
    
    if (loadEDF(filePath, data)) return true;
    if (loadCSV(filePath, data)) return true;
    
    qWarning() << "Unsupported file format:" << filePath;
    return false;
}

bool saveFile(const QString &filePath, const EEGData &data) {
    QString ext = QFileInfo(filePath).suffix().toLower();
    
    if (ext == "edf") return saveEDF(filePath, data);
    return saveCSV(filePath, data);
}



// ================== EDF LOADER ==================

static bool loadEDF(const QString &filePath, EEGData &data) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open EDF:" << filePath;
        return false;
    }
    
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    
    // ===== READ HEADER =====
    char header[256];
    if (stream.readRawData(header, 256) != 256) {
        qWarning() << "Failed to read EDF header";
        file.close();
        return false;
    }
    
    // Parse basic info from header
    QString version = QString::fromLatin1(header, 8);
    QString patientID = QString::fromLatin1(header + 8, 80);
    QString recordingInfo = QString::fromLatin1(header + 88, 80);
    QString startDate = QString::fromLatin1(header + 168, 8);
    QString startTime = QString::fromLatin1(header + 176, 8);
    QString numSignalsStr = QString::fromLatin1(header + 252, 4);
    
    bool ok;
    int numSignals = numSignalsStr.trimmed().toInt(&ok);
    if (!ok || numSignals <= 0) {
        qWarning() << "Invalid number of signals:" << numSignalsStr;
        file.close();
        return false;
    }
    
    // Record duration is in the main header (bytes 244-251)
    double recordDuration = QString::fromLatin1(header + 244, 8).trimmed().toDouble(&ok);
    if (!ok || recordDuration <= 0) {
        recordDuration = 1.0;
    }

    // ===== READ SIGNAL HEADERS =====
    // Each field is stored for all signals before the next field starts.
    bool headerOk = true;
    auto readField = [&](int width) {
        QVector<QString> values(numSignals);
        QByteArray buf(width, ' ');
        for (int i = 0; i < numSignals; ++i) {
            if (stream.readRawData(buf.data(), width) != width) headerOk = false;
            values[i] = QString::fromLatin1(buf).trimmed();
        }
        return values;
    };

    QVector<QString> labels = readField(16);
    readField(80); // transducer type
    QVector<QString> units = readField(8);
    QVector<QString> physMinStr = readField(8);
    QVector<QString> physMaxStr = readField(8);
    QVector<QString> digMinStr = readField(8);
    QVector<QString> digMaxStr = readField(8);
    readField(80); // prefiltering
    QVector<QString> samplesStr = readField(8);
    readField(32); // reserved

    if (!headerOk) {
        qWarning() << "Failed to read EDF signal headers";
        file.close();
        return false;
    }

    QVector<double> physMin(numSignals), physMax(numSignals), digMin(numSignals), digMax(numSignals);
    QVector<int> samplesPerRecord(numSignals);
    for (int i = 0; i < numSignals; ++i) {
        physMin[i] = physMinStr[i].toDouble();
        physMax[i] = physMaxStr[i].toDouble();
        digMin[i] = digMinStr[i].toDouble();
        digMax[i] = digMaxStr[i].toDouble();
        samplesPerRecord[i] = samplesStr[i].toInt(&ok);
        if (!ok || samplesPerRecord[i] < 0) {
            qWarning() << "Invalid samples per record for signal" << i << labels[i];
            file.close();
            return false;
        }
    }

    // ===== READ DATA =====
    data.clear();
    
    // Get current position (end of headers)
    qint64 headerEndPos = file.pos();
    
    // Calculate total samples per record
    int totalSamplesPerRecord = 0;
    for (int i = 0; i < numSignals; ++i) {
        totalSamplesPerRecord += samplesPerRecord[i];
    }
    
    // Calculate bytes per record (2 bytes per sample in EDF)
    int bytesPerRecord = totalSamplesPerRecord * 2;
    if (bytesPerRecord <= 0) {
        qWarning() << "EDF has no samples per record";
        file.close();
        return false;
    }
    
    // Calculate number of records from file size
    qint64 fileSize = file.size();
    qint64 dataSize = fileSize - headerEndPos;
    int numRecords = dataSize / bytesPerRecord;
    
    // Allocate raw data storage
    QVector<QVector<short>> rawData(numSignals);
    for (int i = 0; i < numSignals; ++i) {
        int totalSamples = samplesPerRecord[i] * numRecords;
        rawData[i].resize(totalSamples);
        if (i < 8) {
            qDebug() << "Allocating" << totalSamples << "samples for channel" << i << labels[i];
        }
    }
    
    // Seek to data start
    file.seek(headerEndPos);
    
    // Read data record by record
    int totalSamplesRead = 0;
    for (int rec = 0; rec < numRecords; ++rec) {
        for (int sig = 0; sig < numSignals; ++sig) {
            int offset = rec * samplesPerRecord[sig];
            
            // Read each sample
            for (int s = 0; s < samplesPerRecord[sig]; ++s) {
                short sample;
                qint64 bytesRead = file.read((char*)&sample, sizeof(short));
                
                if (bytesRead != sizeof(short)) {
                    qWarning() << "Failed to read sample" << s << "for signal" << sig 
                              << "in record" << rec;
                    file.close();
                    return false;
                }
                
                // Byte swap if needed (EDF is little-endian)
                if (QSysInfo::ByteOrder == QSysInfo::BigEndian) {
                    sample = ((sample & 0xFF) << 8) | ((sample >> 8) & 0xFF);
                }
                
                rawData[sig][offset + s] = sample;
                totalSamplesRead++;
            }
        }
    }
    
    
    // Convert raw data to EEG channels
    for (int sig = 0; sig < numSignals; ++sig) {
        // Skip annotation channels
        if (labels[sig].contains("EDF Annotations", Qt::CaseInsensitive) ||
            labels[sig].contains("Annotation", Qt::CaseInsensitive)) {
            qDebug() << "Skipping annotation channel:" << sig << labels[sig];
            readAnnotations(rawData[sig], data);
            continue;
        }
        
        EEGChannel channel;
        channel.label = labels[sig];
        if (channel.label.isEmpty()) {
            channel.label = QString("CH%1").arg(sig + 1);
        }
        channel.unit = units[sig].isEmpty() ? QString("µV") : units[sig];
        
        // Calculate sampling rate
        channel.samplingRate = samplesPerRecord[sig] / recordDuration;
        
        // EDF calibration: physical = (digital - digMin) * scale + physMin
        double scale = 1.0, offset = 0.0;
        if (digMax[sig] != digMin[sig]) {
            scale = (physMax[sig] - physMin[sig]) / (digMax[sig] - digMin[sig]);
            offset = physMin[sig] - digMin[sig] * scale;
        }
        channel.physicalMin = physMin[sig];
        channel.physicalMax = physMax[sig];
        channel.digitalMin = digMin[sig];
        channel.digitalMax = digMax[sig];
        
        // Convert samples
        int numSamples = rawData[sig].size();
        channel.data.resize(numSamples);
        
        for (int i = 0; i < numSamples; ++i) {
            channel.data[i] = rawData[sig][i] * scale + offset;
        }
        
        data.addChannel(channel);
        
        // Debug output for first few channels
        if (sig < 5 && numSamples > 0) {
            double minVal = *std::min_element(channel.data.begin(), channel.data.end());
            double maxVal = *std::max_element(channel.data.begin(), channel.data.end());
            double meanVal = std::accumulate(channel.data.begin(), channel.data.end(), 0.0) / numSamples;
        }
    }
    
    // Set metadata
    data.setPatientInfo(patientID.trimmed());
    data.setRecordingInfo(recordingInfo.trimmed());
    
    // Parse date/time
    QDateTime startDT = QDateTime::fromString(
        startDate.trimmed() + " " + startTime.trimmed(), 
        "dd.MM.yy hh.mm.ss"
    );
    if (startDT.isValid()) {
        data.setStartDateTime(startDT);
    }
    
    file.close();
    return true;
}

// ================== CSV LOADER ==================

static bool loadCSV(const QString &filePath, EEGData &data) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open CSV:" << filePath;
        return false;
    }
    
    QTextStream stream(&file);
    QStringList lines;
    
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (!line.isEmpty() && !line.startsWith("#")) {
            lines.append(line);
        }
    }
    file.close();
    
    if (lines.isEmpty()) {
        qWarning() << "Empty CSV file";
        return false;
    }
    
    data.clear();
    
    // Parse header
    QString headerLine = lines.first();
    QStringList headers = headerLine.split(',');
    if (headers.size() < 2) headers = headerLine.split('\t');
    if (headers.size() < 2) headers = headerLine.split(';');
    
    if (headers.size() < 2) {
        qWarning() << "Invalid CSV format";
        return false;
    }
    
    // Create channels
    int numChannels = headers.size() - 1;
    QVector<QVector<double>> channelData(numChannels);
    
    // Parse data
    for (int row = 1; row < lines.size(); ++row) {
        QString line = lines[row];
        QStringList values = line.split(',');
        if (values.size() < 2) values = line.split('\t');
        if (values.size() < 2) values = line.split(';');
        
        if (values.size() != headers.size()) {
            qWarning() << "Row" << row << "has wrong number of values";
            continue;
        }
        
        for (int ch = 0; ch < numChannels; ++ch) {
            bool ok;
            double value = values[ch + 1].toDouble(&ok);
            channelData[ch].append(ok ? value : 0.0);
        }
    }
    
    // Sampling rate from the time column if there is one (as written by saveCSV)
    double samplingRate = 250.0;
    if (headers[0].trimmed().startsWith("Time", Qt::CaseInsensitive) && lines.size() > 2) {
        QRegularExpression sep("[,;\t]");
        double t0 = lines[1].split(sep).first().toDouble();
        double t1 = lines.last().split(sep).first().toDouble();
        if (t1 > t0) samplingRate = (lines.size() - 2) / (t1 - t0);
    }
    
    // Create EEG channels
    for (int i = 0; i < numChannels; ++i) {
        EEGChannel channel;
        channel.label = headers[i + 1].trimmed();
        if (channel.label.isEmpty()) {
            channel.label = QString("Channel_%1").arg(i + 1);
        }
        channel.unit = "uV";
        channel.samplingRate = samplingRate;
        channel.data = channelData[i];
        
        data.addChannel(channel);
    }
    
    QFileInfo info(filePath);
    data.setPatientInfo(info.baseName());
    data.setRecordingInfo("CSV Import");
    return true;
}

// ================== EDF SAVER ==================

static bool saveEDF(const QString &filePath, const EEGData &data) {
    if (data.isEmpty()) {
        qWarning() << "Cannot save empty data to EDF";
        return false;
    }
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Failed to create EDF file";
        return false;
    }
    
    // Simple EDF writer
    QByteArray header(256, ' ');
    
    // Version
    memcpy(header.data(), "0       ", 8);
    
    // Patient ID
    QString patient = data.patientInfo().left(80);
    memcpy(header.data() + 8, patient.leftJustified(80, ' ').toLatin1().constData(), 80);
    
    // Recording ID
    QString recording = data.recordingInfo().left(80);
    memcpy(header.data() + 88, recording.leftJustified(80, ' ').toLatin1().constData(), 80);
    
    // Start date/time
    QDateTime dt = data.startDateTime();
    QString dateStr = dt.toString("dd.MM.yy");
    QString timeStr = dt.toString("hh.mm.ss");
    memcpy(header.data() + 168, dateStr.leftJustified(8, ' ').toLatin1().constData(), 8);
    memcpy(header.data() + 176, timeStr.leftJustified(8, ' ').toLatin1().constData(), 8);
    
    // Number of signals
    int numSignals = data.channelCount();
    QString numSignalsStr = QString::number(numSignals);
    memcpy(header.data() + 252, numSignalsStr.leftJustified(4, ' ').toLatin1().constData(), 4);
    
    // Data records of 1 second each
    QVector<int> spr(numSignals);
    int numRecords = 0;
    for (int i = 0; i < numSignals; ++i) {
        spr[i] = qMax(1, qRound(data.channel(i).samplingRate));
        numRecords = qMax(numRecords, (data.channel(i).data.size() + spr[i] - 1) / spr[i]);
    }
    auto field = [](const QString &s, int width) { return s.left(width).leftJustified(width, ' ').toLatin1(); };
    auto num8 = [](double v) {
        for (int p = 8; p > 1; --p) {
            QString s = QString::number(v, 'g', p);
            if (s.size() <= 8) return s;
        }
        return QString::number(v, 'g', 1);
    };
    memcpy(header.data() + 184, field(QString::number(256 * (numSignals + 1)), 8).constData(), 8);
    memcpy(header.data() + 236, field(QString::number(numRecords), 8).constData(), 8);
    memcpy(header.data() + 244, field("1", 8).constData(), 8);
    
    // Write header
    file.write(header);
    
    // Signal headers; physical range comes from the data so nothing is clipped
    QVector<double> physMin(numSignals), physMax(numSignals);
    QVector<QStringList> fields(10);
    for (int i = 0; i < numSignals; ++i) {
        const EEGChannel &ch = data.channel(i);
        double mn = -1.0, mx = 1.0;
        if (!ch.data.isEmpty()) {
            mn = *std::min_element(ch.data.begin(), ch.data.end());
            mx = *std::max_element(ch.data.begin(), ch.data.end());
        }
        if (mx <= mn) { mn -= 1.0; mx += 1.0; }
        physMin[i] = num8(mn).toDouble();
        physMax[i] = num8(mx).toDouble();
        QString unit = ch.unit.isEmpty() ? QString("uV") : ch.unit;
        fields[0] << ch.label;
        fields[1] << "";
        fields[2] << unit.replace(QString::fromUtf8("µ"), "u");
        fields[3] << num8(mn);
        fields[4] << num8(mx);
        fields[5] << "-32768";
        fields[6] << "32767";
        fields[7] << "";
        fields[8] << QString::number(spr[i]);
        fields[9] << "";
    }
    const int widths[10] = {16, 80, 8, 8, 8, 8, 8, 80, 8, 32};
    for (int f = 0; f < 10; ++f) {
        for (const QString &v : fields[f]) file.write(field(v, widths[f]));
    }
    
    // Data records: 16-bit little-endian samples, last record padded with zeros
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    for (int r = 0; r < numRecords; ++r) {
        for (int i = 0; i < numSignals; ++i) {
            const QVector<double> &d = data.channel(i).data;
            double scale = (physMax[i] - physMin[i]) / 65535.0;
            for (int k = 0; k < spr[i]; ++k) {
                int idx = r * spr[i] + k;
                double v = idx < d.size() ? d[idx] : 0.0;
                out << qint16(qBound(-32768.0, std::round((v - physMin[i]) / scale) - 32768.0, 32767.0));
            }
        }
    }
    
    file.close();
    return true;
}

// ================== CSV SAVER ==================

static bool saveCSV(const QString &filePath, const EEGData &data) {
    if (data.isEmpty()) {
        qWarning() << "Cannot save empty data to CSV";
        return false;
    }
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to create CSV file";
        return false;
    }
    
    QTextStream stream(&file);
    
    // Write header
    stream << "Time(s)";
    for (int i = 0; i < data.channelCount(); ++i) {
        stream << "," << data.channel(i).label;
    }
    stream << "\n";
    
    // Find max samples and get actual sampling rate
    int maxSamples = 0;
    double samplingRate = 250.0; // Default
    
    for (int i = 0; i < data.channelCount(); ++i) {
        maxSamples = qMax(maxSamples, data.channel(i).data.size());
        if (data.channel(i).samplingRate > 0) {
            samplingRate = data.channel(i).samplingRate; // Use actual rate
        }
    }
    
    // Write data
    for (int sample = 0; sample < maxSamples; ++sample) {
        double time = sample / samplingRate;  // Use actual sampling rate
        stream << QString::number(time, 'f', 6);
        
        for (int ch = 0; ch < data.channelCount(); ++ch) {
            stream << ",";
            if (sample < data.channel(ch).data.size()) {
                stream << QString::number(data.channel(ch).data[sample], 'f', 6);
            } else {
                stream << "0";
            }
        }
        stream << "\n";
    }
    
    file.close();   
    return true;
}

} 