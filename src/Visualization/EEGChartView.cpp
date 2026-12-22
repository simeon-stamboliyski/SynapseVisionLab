#include "EEGChartView.h"
#include "../Core/SegmentSteps.h"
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
      m_isPanning(false),
      m_isZooming(false),
      m_selectedChannel(-1) {
    
    setChart(m_chart);
    setRenderHint(QPainter::Antialiasing);
    setRubberBand(QChartView::RectangleRubberBand);
    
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
        connect(data, &EEGData::eventsChanged, this, &EEGChartView::updateChart);
    }
    updateChart();
}

void EEGChartView::createChart() {
    m_chart->setTitle("EEG Signals");
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->legend()->setVisible(false);
    m_chart->legend()->setAlignment(Qt::AlignBottom);
    
    QValueAxis *axisX = new QValueAxis;
    axisX->setTitleText("Time (s)");
    axisX->setLabelFormat("%.2f");
    axisX->setGridLineVisible(m_showGrid);
    axisX->setMinorGridLineVisible(false);
    
    QCategoryAxis *axisY = new QCategoryAxis;
    axisY->setTitleText("Channel");
    axisY->setLabelFormat("%.0f");
    axisY->setGridLineVisible(m_showGrid);
    axisY->setMinorGridLineVisible(false);
    
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    
    setChart(m_chart);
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

void EEGChartView::updateChart() {
    if (!m_eegData || m_eegData->isEmpty()) {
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
        int penWidth = isSelected ? 3 : 1;
        QColor color = getChannelColor(i, isSelected);
        if (m_dark) color = QColor::fromHslF(qMax(0.0, color.hslHueF()), color.hslSaturationF(), 0.7);
        if (!channel.color.isEmpty() && !isSelected) color = QColor(channel.color);
        series->setPen(QPen(color, penWidth));
        
        // Add data points with bounds checking
        int startSample = static_cast<int>(m_startTime * channel.samplingRate);
        int endSample = static_cast<int>((m_startTime + m_duration) * channel.samplingRate);
        startSample = qMax(0, startSample);
        endSample = qMin(channel.data.size() - 1, endSample);
        
        if (startSample <= endSample) {
            // Downsample for performance
            int step = qMax(1, (endSample - startSample) / 2000);
            double offset = m_overlay ? 0.0 : (m_visibleChannels.size() - 1 - i) * m_offsetScale;
            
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
    
    drawEvents(axisX, axisY);

    // Update axes ranges
    axisX->setRange(m_startTime, m_startTime + m_duration);
    
    m_chart->legend()->setVisible(m_overlay && m_visibleChannels.size() <= 20);

    // Calculate Y-axis range based on visible channels
    if (!m_visibleChannels.isEmpty()) {
        if (QCategoryAxis *names = qobject_cast<QCategoryAxis*>(axisY)) {
            if (m_overlay) labelMicrovolts(names);
            else labelChannels(names);
        }
        axisY->setRange(yBottom(), yTop());
    }
    styleGrid(axisX, axisY);
    
    m_chart->update();
}

double EEGChartView::yBottom() const {
    return m_overlay ? -m_offsetScale : -0.5 * m_offsetScale;
}

double EEGChartView::yTop() const {
    return m_overlay ? m_offsetScale : (m_visibleChannels.size() - 0.5) * m_offsetScale;
}

double EEGChartView::timeAt(const QPoint &pos) const {
    double time = m_chart->mapToValue(m_chart->mapFromScene(mapToScene(pos))).x();
    return qBound(m_startTime, time, m_startTime + m_duration);
}

void EEGChartView::drawEvents(QValueAxis *axisX, QValueAxis *axisY) {
    QColor color = m_dark ? QColor(255, 130, 130) : QColor(Qt::darkRed);
    for (const EEGEvent &ev : m_eegData->events()) {
        if (ev.onset < m_startTime || ev.onset > m_startTime + m_duration) continue;
        if (isBadSegment(ev)) continue;

        QLineSeries *line = new QLineSeries();
        line->setPen(QPen(color, 1, Qt::DashLine));
        line->append(ev.onset, yBottom());
        line->append(ev.onset, yTop());

        QScatterSeries *name = new QScatterSeries();
        name->setMarkerSize(1);
        name->setColor(Qt::transparent);
        name->setBorderColor(Qt::transparent);
        name->setPointLabelsFormat(ev.label);
        name->setPointLabelsColor(color);
        name->setPointLabelsClipping(false);
        name->setPointLabelsVisible(true);
        name->append(ev.onset, yTop());

        for (QXYSeries *series : QVector<QXYSeries*>{line, name}) {
            m_series.append(series);
            m_chart->addSeries(series);
            series->attachAxis(axisX);
            series->attachAxis(axisY);
            for (QLegendMarker *marker : m_chart->legend()->markers(series)) marker->setVisible(false);
        }
    }
}

void EEGChartView::drawForeground(QPainter *painter, const QRectF &rect) {
    QChartView::drawForeground(painter, rect);
    if (!m_eegData || m_series.isEmpty()) return;
    for (const EEGEvent &ev : m_eegData->events()) {
        if (isBadSegment(ev)) drawBadSegment(painter, ev.onset, ev.onset + ev.duration, ev.label);
    }
    if (m_isMarking) drawBadSegment(painter, qMin(m_markStart, m_markEnd), qMax(m_markStart, m_markEnd), "");
}

void EEGChartView::drawBadSegment(QPainter *painter, double start, double end, const QString &label) {
    start = qMax(start, m_startTime);
    end = qMin(end, m_startTime + m_duration);
    if (end <= start) return;
    QPointF topLeft = m_chart->mapToScene(m_chart->mapToPosition(QPointF(start, yTop())));
    QPointF bottomRight = m_chart->mapToScene(m_chart->mapToPosition(QPointF(end, yBottom())));
    painter->fillRect(QRectF(topLeft, bottomRight), QColor(220, 40, 40, 60));
    painter->setPen(m_dark ? QColor(255, 150, 150) : QColor(Qt::darkRed));
    painter->drawText(QPointF(topLeft.x() + 2, bottomRight.y() - 4), label.mid(4));
}

void EEGChartView::labelChannels(QCategoryAxis *axis) {
    for (const QString &label : axis->categoriesLabels()) axis->remove(label);
    axis->setTitleText("Channel");
    axis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionCenter);
    axis->setStartValue(yBottom());
    int count = m_visibleChannels.size();
    for (int i = count - 1; i >= 0; --i) {
        if (m_visibleChannels[i] >= m_eegData->channelCount()) continue;
        axis->append(m_eegData->channel(m_visibleChannels[i]).label, (count - i - 0.5) * m_offsetScale);
    }
}

void EEGChartView::labelMicrovolts(QCategoryAxis *axis) {
    for (const QString &label : axis->categoriesLabels()) axis->remove(label);
    axis->setTitleText("µV");
    axis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    axis->setStartValue(yBottom());
    for (double part : {-1.0, -0.5, 0.0, 0.5, 1.0}) {
        double height = part * m_offsetScale;
        axis->append(QString::number(height / m_verticalScale, 'f', 0), height);
    }
}

void EEGChartView::styleGrid(QValueAxis *axisX, QValueAxis *axisY) {
    bool fits = m_grid.seconds > 0 && m_duration / m_grid.seconds <= 100;
    axisX->setTickType(fits ? QValueAxis::TicksDynamic : QValueAxis::TicksFixed);
    if (fits) axisX->setTickInterval(m_grid.seconds);
    axisX->setLabelFormat(fits ? "%g" : "%.2f");
    QColor color = m_dark ? QColor(86, 87, 88) : QColor(226, 226, 226);
    if (m_grid.color.isValid()) color = m_grid.color;
    axisX->setGridLinePen(QPen(color, 1, m_grid.line));
    axisY->setGridLinePen(QPen(color, 1, m_grid.line));
}

void EEGChartView::setGrid(const GridStyle &grid) {
    m_grid = grid;
    updateChart();
}

void EEGChartView::setOverlay(bool overlay) {
    m_overlay = overlay;
    updateChart();
}

void EEGChartView::setVisibleChannels(const QVector<int> &channels) {
    m_visibleChannels = channels;
    updateChart();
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

void EEGChartView::setDark(bool dark) {
    m_dark = dark;
    m_chart->setTheme(dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    setShowGrid(m_showGrid);
    updateChart();
}

void EEGChartView::setShowGrid(bool show) {
    m_showGrid = show;
    QList<QAbstractAxis*> axesX = m_chart->axes(Qt::Horizontal);
    QList<QAbstractAxis*> axesY = m_chart->axes(Qt::Vertical);
    QValueAxis *axisX = axesX.isEmpty() ? nullptr : static_cast<QValueAxis*>(axesX.first());
    QValueAxis *axisY = axesY.isEmpty() ? nullptr : static_cast<QValueAxis*>(axesY.first());
    axisX->setGridLineVisible(show);
    axisY->setGridLineVisible(show);
    m_chart->update();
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
    } else if (event->button() == Qt::LeftButton && event->modifiers() & Qt::AltModifier) {
        m_isMarking = true;
        m_markStart = m_markEnd = timeAt(event->pos());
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
    } else if (m_isMarking) {
        m_markEnd = timeAt(event->pos());
        viewport()->update();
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
    } else if (m_isMarking && event->button() == Qt::LeftButton) {
        m_isMarking = false;
        viewport()->update();
        double start = qMin(m_markStart, m_markEnd);
        double end = qMax(m_markStart, m_markEnd);
        if (end > start) emit segmentMarked(start, end);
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
    case Qt::Key_G:
        setShowGrid(!m_showGrid);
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
        return Qt::yellow; 
    }
    
    static const QVector<QColor> colors = {
        Qt::blue, Qt::red, Qt::green, Qt::magenta,
        Qt::darkCyan, Qt::darkYellow, Qt::darkMagenta, Qt::darkBlue,
        Qt::darkRed, Qt::darkGreen, Qt::cyan, Qt::yellow
    };
    return colors[index % colors.size()];
}