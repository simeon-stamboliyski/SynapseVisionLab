#ifndef EEGCHARTVIEW_H
#define EEGCHARTVIEW_H

#include <QWidget>
#include <QChartView>
#include <QtCharts>
#include "../DataModels/EEGData.h"

QT_CHARTS_USE_NAMESPACE

struct GridStyle {
    double seconds = 0.0;  
    QColor color;          
    Qt::PenStyle line = Qt::SolidLine;
};

class EEGChartView : public QChartView {
    Q_OBJECT
    
public:
    explicit EEGChartView(QWidget *parent = nullptr);
    ~EEGChartView();
    
    void setEEGData(EEGData *data);
    void updateChart();
    void setVisibleChannels(const QVector<int> &channels);

    void selectAllChannels();
    QVector<int> getVisibleChannels() const { return m_visibleChannels; }

    void setTimeRange(double startTime, double duration);
    void setVerticalScale(double scale);
    void setOffsetScale(double offset);
    void setShowGrid(bool show);
    void setDark(bool dark);
    void setOverlay(bool overlay);
    void setGrid(const GridStyle &grid);
    GridStyle grid() const { return m_grid; }
    void setSelectedChannel(int channel);
    void clearSelectedChannel();
    
    double currentStartTime() const { return m_startTime; }
    double currentDuration() const { return m_duration; }
    
signals:
    void timeRangeChanged(double start, double duration);
    void visibleChannelsChanged(const QVector<int> &channels);
    void segmentMarked(double start, double end);
    
protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void drawForeground(QPainter *painter, const QRectF &rect) override;
    
private:
    void createChart();
    QColor getChannelColor(int index, bool isSelected) const;
    void drawEvents(QValueAxis *axisX, QValueAxis *axisY);
    void drawBadSegment(QPainter *painter, double start, double end, const QString &label);
    void labelChannels(QCategoryAxis *axis);
    void labelMicrovolts(QCategoryAxis *axis);
    void styleGrid(QValueAxis *axisX, QValueAxis *axisY);
    double yBottom() const;
    double yTop() const;
    double timeAt(const QPoint &pos) const;
    
private:
    EEGData *m_eegData;
    QChart *m_chart;
    QVector<QXYSeries*> m_series;
    QVector<int> m_visibleChannels;
    
    double m_startTime;
    double m_duration;
    double m_verticalScale;
    double m_offsetScale;
    bool m_showGrid;
    bool m_dark = false;
    bool m_overlay = false;
    GridStyle m_grid;
    int m_selectedChannel;
    
    QPoint m_lastMousePos;
    bool m_isPanning;
    bool m_isZooming;
    bool m_isMarking = false;
    double m_markStart = 0.0;
    double m_markEnd = 0.0;
};
#endif