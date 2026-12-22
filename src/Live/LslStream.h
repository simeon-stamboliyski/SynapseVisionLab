#pragma once
#include <QObject>
#include <QStringList>
#include <memory>

class EEGData;

class LslStream : public QObject {
    Q_OBJECT

public:
    explicit LslStream(QObject *parent = nullptr);
    ~LslStream();

    static bool available();
    QStringList find();
    void start(int index, EEGData *data);
    void stop();
    bool isRunning() const { return m_timer != 0; }

signals:
    void updated();
    void stopped(const QString &reason);

protected:
    void timerEvent(QTimerEvent *) override;

private:
    void readSignal();
    void readMarkers();

    struct Streams;
    std::unique_ptr<Streams> m_streams;
    EEGData *m_data = nullptr;
    int m_timer = 0;
};
