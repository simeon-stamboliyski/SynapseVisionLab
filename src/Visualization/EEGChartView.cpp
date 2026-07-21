#include "EEGChartView.h"
#include "UI/WorkbenchTheme.h"
#include <QValueAxis>
#include <QDateTimeAxis>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QDebug>
#include <cmath>

EEGChartView::EEGChartView(QWidget *parent) 
    : QChartView(parent), 
      m_eegData(nullptr),
      m_chart(new QChart()),
      m_startTime(0.0),
      m_duration(10.0),
      m_verticalScale(1.0),
      m_offsetScale(100.0),
      m_showGrid(true),
      m_lightSurface(false),
      m_isPanning(false),
      m_isZooming(false),
      m_selectedChannel(-1) {
    
    setChart(m_chart);
    setRenderHint(QPainter::Antialiasing);
    setRubberBand(QChartView::RectangleRubberBand);
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    setMouseTracking(true);
    WorkbenchTheme::polishChartView(this);
    
    createChart();
    
    m_visibleChannels.clear();
}

EEGChartView::~EEGChartView() {
    qDeleteAll(m_series);
    m_series.clear();
}

void EEGChartView::setEEGData(EEGData *data) {
    m_eegData = data;
    if (data) {
        connect(data, &EEGData::dataChanged, this, &EEGChartView::updateChart);
    }
    updateChart();
}

void EEGChartView::createChart() {
    m_chart->setTitle("EEG Signals");
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);
    
    QValueAxis *axisX = new QValueAxis;
    axisX->setTitleText("Time (s)");
    axisX->setLabelFormat("%.2f");
    axisX->setTickCount(7);
    axisX->setGridLineVisible(m_showGrid);
    axisX->setMinorGridLineVisible(false);
    
    QValueAxis *axisY = new QValueAxis;
    axisY->setTitleText("Amplitude (uV)");
    axisY->setLabelFormat("%.0f");
    axisY->setTickCount(7);
    axisY->setGridLineVisible(m_showGrid);
    axisY->setMinorGridLineVisible(false);
    
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    
    refreshChartAppearance();
    setChart(m_chart);
}

void EEGChartView::refreshChartAppearance() {
    if (m_lightSurface) {
        WorkbenchTheme::polishLightChart(m_chart);
    } else {
        WorkbenchTheme::polishChart(m_chart);
    }

    const QList<QAbstractAxis*> horizontalAxes = m_chart->axes(Qt::Horizontal);
    for (QAbstractAxis *axis : horizontalAxes) {
        if (QValueAxis *valueAxis = qobject_cast<QValueAxis*>(axis)) {
            if (m_lightSurface) {
                WorkbenchTheme::polishLightAxis(valueAxis, m_showGrid);
            } else {
                WorkbenchTheme::polishAxis(valueAxis, m_showGrid);
            }
        }
    }

    const QList<QAbstractAxis*> verticalAxes = m_chart->axes(Qt::Vertical);
    for (QAbstractAxis *axis : verticalAxes) {
        if (QValueAxis *valueAxis = qobject_cast<QValueAxis*>(axis)) {
            if (m_lightSurface) {
                WorkbenchTheme::polishLightAxis(valueAxis, m_showGrid);
            } else {
                WorkbenchTheme::polishAxis(valueAxis, m_showGrid);
            }
        }
    }
}

void EEGChartView::selectAllChannels() {
    m_visibleChannels.clear();
    if (m_eegData) {
        for (int i = 0; i < m_eegData->channelCount(); ++i) {
            m_visibleChannels.append(i);
        }
    }
    updateChart();
    emit visibleChannelsChanged(m_visibleChannels);
}

void EEGChartView::selectFirstNChannels(int n) {
    m_visibleChannels.clear();
    if (m_eegData) {
        int maxChannels = qMin(n, m_eegData->channelCount());
        for (int i = 0; i < maxChannels; ++i) {
            m_visibleChannels.append(i);
        }
    }
    updateChart();
    emit visibleChannelsChanged(m_visibleChannels);
}

void EEGChartView::clearVisibleChannels() {
    m_visibleChannels.clear();
    updateChart();
    emit visibleChannelsChanged(m_visibleChannels);
}

bool EEGChartView::isChannelVisible(int channelIndex) const {
    return m_visibleChannels.contains(channelIndex);
}

void EEGChartView::updateChart() {
    if (!m_eegData || m_eegData->isEmpty()) {
        // Clear all series
        for (auto series : m_series) {
            m_chart->removeSeries(series);
            delete series;
        }
        m_series.clear();
        return;
    }
    
    // Check if visible channels are valid
    if (m_visibleChannels.isEmpty()) {
        // Clear chart but don't crash
        for (auto series : m_series) {
            m_chart->removeSeries(series);
            delete series;
        }
        m_series.clear();
        return;
    }
    
    // Remove old series
    for (auto series : m_series) {
        m_chart->removeSeries(series);
        delete series;
    }
    m_series.clear();
    
    // Get axes first
    QList<QAbstractAxis*> axesX = m_chart->axes(Qt::Horizontal);
    QList<QAbstractAxis*> axesY = m_chart->axes(Qt::Vertical);
    QValueAxis *axisX = axesX.isEmpty() ? nullptr : qobject_cast<QValueAxis*>(axesX.first());
    QValueAxis *axisY = axesY.isEmpty() ? nullptr : qobject_cast<QValueAxis*>(axesY.first());
    
    if (!axisX || !axisY) {
        qWarning() << "Failed to get chart axes, recreating chart";
        createChart();
        axesX = m_chart->axes(Qt::Horizontal);
        axesY = m_chart->axes(Qt::Vertical);
        axisX = axesX.isEmpty() ? nullptr : qobject_cast<QValueAxis*>(axesX.first());
        axisY = axesY.isEmpty() ? nullptr : qobject_cast<QValueAxis*>(axesY.first());
        if (!axisX || !axisY) {
            qCritical() << "Cannot get chart axes even after recreation";
            return;
        }
    }
    
    // Create new series for visible channels
    int channelCount = m_eegData->channelCount();
    
    for (int i = 0; i < m_visibleChannels.size(); ++i) {
        int channelIndex = m_visibleChannels[i];
        
        // Bounds check
        if (channelIndex < 0 || channelIndex >= m_eegData->channelCount()) {
            qWarning() << "Skipping invalid channel index:" << channelIndex;
            continue;
        }
        
        const EEGChannel &channel = m_eegData->channel(channelIndex);
        
        // Empty data check
        if (channel.data.isEmpty()) {
            qWarning() << "Channel" << channelIndex << "has empty data";
            continue;
        }
        
        QLineSeries *series = new QLineSeries();
        series->setName(channel.label);

        bool isSelected = (channelIndex == m_selectedChannel);
        qreal penWidth = isSelected ? 2.8 : 1.45;
        QColor color = getChannelColor(i, isSelected);
        QPen pen(color, penWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        pen.setCosmetic(true);
        series->setPen(pen);
        
        // Add data points with bounds checking
        int startSample = static_cast<int>(m_startTime * channel.samplingRate);
        int endSample = static_cast<int>((m_startTime + m_duration) * channel.samplingRate);
        startSample = qMax(0, startSample);
        endSample = qMin(channel.data.size() - 1, endSample);
        
        if (startSample <= endSample) {
            // Downsample for performance
            int step = qMax(1, (endSample - startSample) / 2000);
            double offset = i * m_offsetScale;
            
            for (int s = startSample; s <= endSample; s += step) {
                // Extra bounds check
                if (s >= 0 && s < channel.data.size()) {
                    double time = s / channel.samplingRate;
                    double value = channel.data[s] * m_verticalScale + offset;
                    series->append(time, value);
                }
            }
        } else {
            qWarning() << "Invalid sample range for channel" << channelIndex;
        }
        
        m_series.append(series);
        m_chart->addSeries(series);
        
        // Attach to axes
        series->attachAxis(axisX);
        series->attachAxis(axisY);
    }
    
    // Update axes ranges
    axisX->setRange(m_startTime, m_startTime + m_duration);
    
    // Calculate Y-axis range based on visible channels
    if (!m_visibleChannels.isEmpty()) {
        double yMin = 0;
        double yMax = m_visibleChannels.size() * m_offsetScale;
        axisY->setRange(yMin - m_offsetScale * 0.5, yMax + m_offsetScale * 0.5);
    }
    
    refreshChartAppearance();
    m_chart->update();
}

void EEGChartView::setVisibleChannels(const QVector<int> &channels) {
    m_visibleChannels = channels;
    updateChart();
    emit visibleChannelsChanged(m_visibleChannels);
}

void EEGChartView::setTimeRange(double startTime, double duration) {
    if (!m_eegData) {
        m_startTime = 0;
        m_duration = 10;
        updateChart();
        return;
    }
    
    double totalDuration = m_eegData->duration();
    
    m_duration = qMin(duration, totalDuration);
    m_duration = qMax(0.1, m_duration);
    
    m_startTime = qBound(0.0, startTime, totalDuration - m_duration);
    
    updateChart();
    emit timeRangeChanged(m_startTime, m_duration);
}

void EEGChartView::setVerticalScale(double scale) {
    m_verticalScale = qMax(0.1, qMin(10.0, scale));
    updateChart();
}

void EEGChartView::setOffsetScale(double offset) {
    m_offsetScale = qMax(10.0, qMin(500.0, offset));
    updateChart();
}

void EEGChartView::setShowGrid(bool show) {
    m_showGrid = show;
    QList<QAbstractAxis*> axesX = m_chart->axes(Qt::Horizontal);
    QList<QAbstractAxis*> axesY = m_chart->axes(Qt::Vertical);
    QValueAxis *axisX = axesX.isEmpty() ? nullptr : static_cast<QValueAxis*>(axesX.first());
    QValueAxis *axisY = axesY.isEmpty() ? nullptr : static_cast<QValueAxis*>(axesY.first());
    if (axisX) {
        axisX->setGridLineVisible(show);
    }
    if (axisY) {
        axisY->setGridLineVisible(show);
    }
    refreshChartAppearance();
    m_chart->update();
}

void EEGChartView::setLightSurface(bool lightSurface) {
    if (m_lightSurface == lightSurface) {
        return;
    }

    m_lightSurface = lightSurface;
    refreshChartAppearance();
    updateChart();
}

void EEGChartView::wheelEvent(QWheelEvent *event) {
    // Just scroll up	Zoom in on chart where mouse is pointing
    // Just scroll down	Zoom out from where mouse is pointing
    // Ctrl + scroll up	Make waves bigger (amplitude)
    // Ctrl + scroll down	Make waves smaller
    // Shift + scroll up	Spread channels apart
    // Shift + scroll down	Squeeze channels together
    // Scroll with no data	Nothing

    int delta = event->angleDelta().y();
    if (delta == 0) return; // Ignore horizontal scrolling
    
    if (event->modifiers() & Qt::ControlModifier) {
        // Vertical zoom (amplitude)
        double factor = (delta > 0) ? 1.1 : 0.9;
        m_verticalScale *= factor;
        m_verticalScale = qBound(0.1, m_verticalScale, 10.0);
        updateChart();
    } 
    else if (event->modifiers() & Qt::ShiftModifier) {
        // Vertical offset adjustment (channel spacing)
        double factor = (delta > 0) ? 1.1 : 0.9;
        m_offsetScale *= factor;
        m_offsetScale = qBound(10.0, m_offsetScale, 500.0);
        updateChart();
    } 
    else {
        // Horizontal zoom (time)
        if (!m_eegData) return;
        
        double maxDuration = m_eegData->duration();
        double cursorTime = 0;
        
        QPointF mousePos = event->position();
        QPointF chartPoint = m_chart->mapToValue(mousePos.toPoint());
        cursorTime = chartPoint.x();
        
        // Calculate zoom factor based on scroll direction
        double factor = (delta > 0) ? 0.8 : 1.25; // Zoom in = 0.8, Zoom out = 1.25
        double newDuration = m_duration * factor;
        
        // Bound the duration
        newDuration = qBound(0.1, newDuration, maxDuration);
        
        // Zoom toward cursor if possible
        if (cursorTime >= m_startTime && cursorTime <= m_startTime + m_duration) {
            // Calculate new start time to keep cursor at same relative position
            double cursorRatio = (cursorTime - m_startTime) / m_duration;
            m_startTime = cursorTime - cursorRatio * newDuration;
        }
        
        // Ensure start time stays within bounds
        m_startTime = qBound(0.0, m_startTime, maxDuration - newDuration);
        m_duration = newDuration;
        
        updateChart();
        emit timeRangeChanged(m_startTime, m_duration);
    }
    
    event->accept();
}

void EEGChartView::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || 
        (event->button() == Qt::LeftButton && event->modifiers() & Qt::ShiftModifier)) {
        m_isPanning = true;
        m_lastMousePos = event->pos();
        setCursor(Qt::ClosedHandCursor);
    } else if (event->button() == Qt::RightButton) {
        m_isZooming = true;
        m_lastMousePos = event->pos();
        setCursor(Qt::SizeAllCursor);
    } else {
        QChartView::mousePressEvent(event);
    }
}

void EEGChartView::mouseMoveEvent(QMouseEvent *event) {
    if (m_isPanning) {
        QPoint delta = event->pos() - m_lastMousePos;
        QRectF plotArea = m_chart->plotArea();
        QList<QAbstractAxis*> axesX = m_chart->axes(Qt::Horizontal);
        QValueAxis *axisX = axesX.isEmpty() ? nullptr : static_cast<QValueAxis*>(axesX.first());
        
        double xRange = axisX->max() - axisX->min();
        double dx = -delta.x() * xRange / plotArea.width();
        
        m_startTime += dx;
        if (m_eegData) {
            double totalDuration = m_eegData->duration();
            m_startTime = qMax(0.0, qMin(m_startTime, totalDuration - m_duration));
        }
        
        m_lastMousePos = event->pos();
        updateChart();
        emit timeRangeChanged(m_startTime, m_duration);
    } else if (m_isZooming) {
        QPoint delta = event->pos() - m_lastMousePos;
        double factor = 1.0 + delta.y() * 0.01;
        m_verticalScale *= factor;
        m_verticalScale = qMax(0.1, qMin(10.0, m_verticalScale));
        m_lastMousePos = event->pos();
        updateChart();
    } else {
        QChartView::mouseMoveEvent(event);
    }
}

void EEGChartView::mouseReleaseEvent(QMouseEvent *event) {
    if (m_isPanning && (event->button() == Qt::MiddleButton || 
                       (event->button() == Qt::LeftButton && event->modifiers() & Qt::ShiftModifier))) {
        m_isPanning = false;
        setCursor(Qt::ArrowCursor);
    } else if (m_isZooming && event->button() == Qt::RightButton) {
        m_isZooming = false;
        setCursor(Qt::ArrowCursor);
    } else {
        QChartView::mouseReleaseEvent(event);
    }
}

void EEGChartView::keyPressEvent(QKeyEvent *event) {
    switch (event->key()) {
    case Qt::Key_Left:
        m_startTime = qMax(0.0, m_startTime - m_duration * 0.1);
        updateChart();
        emit timeRangeChanged(m_startTime, m_duration);
        break;
    case Qt::Key_Right:
        if (m_eegData) {
            double totalDuration = m_eegData->duration();
            m_startTime = qMin(totalDuration - m_duration, m_startTime + m_duration * 0.1);
        }
        updateChart();
        emit timeRangeChanged(m_startTime, m_duration);
        break;
    case Qt::Key_Up:
        m_verticalScale = qMin(10.0, m_verticalScale * 1.1);
        updateChart();
        break;
    case Qt::Key_Down:
        m_verticalScale = qMax(0.1, m_verticalScale * 0.9);
        updateChart();
        break;
    default:
        QChartView::keyPressEvent(event);
    }
}

void EEGChartView::setSelectedChannel(int channel) {
    m_selectedChannel = channel;
    updateChart(); 
}

void EEGChartView::clearSelectedChannel() {
    m_selectedChannel = -1;
    updateChart();
}

QColor EEGChartView::getChannelColor(int index, bool isSelected) const {
    if (isSelected) {
        return m_lightSurface ? QColor("#bf6a12") : WorkbenchTheme::warningColor();
    }

    static const QVector<QColor> darkColors = {
        QColor("#66c7ff"),
        QColor("#7ee0b0"),
        QColor("#f0b56d"),
        QColor("#f58b7f"),
        QColor("#6fd7d4"),
        QColor("#9dc973"),
        QColor("#8eb5ff"),
        QColor("#d69a72"),
        QColor("#a6d8f0"),
        QColor("#c8dd7d"),
        QColor("#efc07b"),
        QColor("#7cb4aa")
    };

    static const QVector<QColor> lightColors = {
        QColor("#0f6bd6"),
        QColor("#2e8b57"),
        QColor("#c06014"),
        QColor("#b33b2e"),
        QColor("#127c75"),
        QColor("#6f7d12"),
        QColor("#4a5fd2"),
        QColor("#8e5b32"),
        QColor("#14709e"),
        QColor("#567b2b"),
        QColor("#9b6c16"),
        QColor("#3e736b")
    };

    const QVector<QColor> &colors = m_lightSurface ? lightColors : darkColors;
    return colors[index % colors.size()];
}
