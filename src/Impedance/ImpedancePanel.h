#pragma once
#include <QMap>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <QtCharts>
#include <memory>

class ImpedancePanel : public QWidget {
    Q_OBJECT

public:
    explicit ImpedancePanel(QWidget *parent = nullptr);
    ~ImpedancePanel();

protected:
    void timerEvent(QTimerEvent *) override;

private:
    void connectOrStop();
    bool openStream();
    QStringList channelNames() const;
    void stop();
    void showChannels(const QStringList &names);
    void addValues(const QVector<double> &kiloOhms);
    void drawHistory();

    struct Stream;
    std::unique_ptr<Stream> m_stream;
    int m_timer = 0;
    double m_seconds = 0.0;
    QVector<QVector<QPointF>> m_history;

    QPushButton *m_connectButton;
    QTableWidget *m_table;
    QtCharts::QChartView *m_chart;
    QLabel *m_summary;
};
