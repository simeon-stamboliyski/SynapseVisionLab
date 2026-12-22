#include "ImpedancePanel.h"
#include "../Utils/Busy.h"
#include "../Utils/TableExport.h"
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

QT_CHARTS_USE_NAMESPACE

struct Verdict {
    double below;
    const char *text;
    QColor color;
};

static const Verdict &verdict(double kiloOhms) {
    static const Verdict verdicts[] = {
        {10, "Good", QColor(60, 160, 80)},
        {25, "Usable", QColor(220, 160, 30)},
        {1e300, "Poor, add gel or press it down", QColor(210, 60, 50)}};
    for (const Verdict &v : verdicts) {
        if (kiloOhms <= v.below) return v;
    }
    return verdicts[2];
}

ImpedancePanel::ImpedancePanel(QWidget *parent) : QWidget(parent) {
    m_connectButton = new QPushButton("Connect");
    QPushButton *exportButton = new QPushButton("Export CSV...");
    m_summary = new QLabel("Shows electrode contact when your amplifier's LSL app sends an impedance stream.");
    m_summary->setWordWrap(true);

    m_table = new QTableWidget(0, 3);
    m_table->setHorizontalHeaderLabels({"Channel", "Impedance (kΩ)", "Contact"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_chart = new QChartView;
    m_chart->setMinimumHeight(160);

    connect(m_connectButton, &QPushButton::clicked, this, &ImpedancePanel::connectOrStop);
    connect(exportButton, &QPushButton::clicked, this, [this] { exportTable(this, m_table, "impedance"); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &ImpedancePanel::drawHistory);

    m_connectButton->setToolTip("Looks for an impedance stream on the network, or stops the current one");
    exportButton->setToolTip("Saves this table as a CSV file");
    m_table->setToolTip("Click a channel to see how it changed over time");
    m_chart->setToolTip("The selected channel since you connected");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(m_connectButton);
    buttons->addWidget(exportButton);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_summary);
    layout->addWidget(m_table, 2);
    layout->addWidget(m_chart, 1);
    layout->addLayout(buttons);
}

void ImpedancePanel::showChannels(const QStringList &names) {
    m_seconds = 0.0;
    m_history = QVector<QVector<QPointF>>(names.size());
    m_table->setRowCount(names.size());
    for (int row = 0; row < names.size(); ++row) {
        m_table->setItem(row, 0, new QTableWidgetItem(names[row]));
        m_table->setItem(row, 1, new QTableWidgetItem);
        m_table->setItem(row, 2, new QTableWidgetItem);
    }
    m_table->selectRow(0);
}

void ImpedancePanel::addValues(const QVector<double> &kiloOhms) {
    int good = 0;
    for (int row = 0; row < kiloOhms.size(); ++row) {
        const Verdict &contact = verdict(kiloOhms[row]);
        if (contact.below == 10) ++good;
        m_table->item(row, 1)->setText(QString::number(kiloOhms[row], 'f', 1));
        m_table->item(row, 2)->setText(contact.text);
        m_table->item(row, 2)->setForeground(contact.color);
        m_history[row].append({m_seconds, kiloOhms[row]});
    }
    m_summary->setText(QString("%1 of %2 electrodes have good contact.").arg(good).arg(kiloOhms.size()));
    drawHistory();
}

void ImpedancePanel::drawHistory() {
    int row = m_table->currentRow();
    if (row < 0 || row >= m_history.size() || m_history[row].isEmpty()) return;
    QLineSeries *line = new QLineSeries;
    line->replace(m_history[row]);
    QChart *chart = new QChart;
    chart->legend()->hide();
    chart->setTitle(m_table->item(row, 0)->text() + " (kΩ, over seconds)");
    chart->addSeries(line);
    chart->createDefaultAxes();
    QValueAxis *kiloOhms = qobject_cast<QValueAxis*>(chart->axes(Qt::Vertical).first());
    kiloOhms->setMin(0);
    kiloOhms->setTickCount(3);
    kiloOhms->setLabelFormat("%.0f");
    QChart *old = m_chart->chart();
    m_chart->setChart(chart);
    delete old;
}

void ImpedancePanel::connectOrStop() {
    if (m_timer) {
        stop();
        return;
    }
    try {
        bool found = false;
        runBusy(window(), "Looking for an impedance stream...", [&] { found = openStream(); });
        if (!found) {
            m_summary->setText("No impedance stream found. Switch on impedance checking in your amplifier's LSL app.");
            return;
        }
    } catch (const std::exception &e) {
        m_summary->setText(e.what());
        return;
    }
    m_connectButton->setText("Stop");
    showChannels(channelNames());
    m_timer = startTimer(500);
}

#ifndef SVL_LSL

struct ImpedancePanel::Stream {};
bool ImpedancePanel::openStream() {
    throw std::runtime_error("This version of the app was built without liblsl.");
}
QStringList ImpedancePanel::channelNames() const { return {}; }
void ImpedancePanel::stop() {}
void ImpedancePanel::timerEvent(QTimerEvent *) {}

#else

#include "../Live/ImpedanceStream.h"

struct ImpedancePanel::Stream {
    std::unique_ptr<lsl::stream_inlet> inlet;
    QStringList names;
    QVector<double> toKiloOhms;
};

bool ImpedancePanel::openStream() {
    for (const lsl::stream_info &found : lsl::resolve_streams(2.0)) {
        if (!isImpedance(found)) continue;
        m_stream.reset(new Stream);
        m_stream->inlet.reset(new lsl::stream_inlet(found));
        lsl::stream_info info = m_stream->inlet->info(5.0);
        lsl::xml_element details = info.desc().child("channels").child("channel");
        for (int i = 0; i < info.channel_count(); ++i) {
            QString name = QString::fromUtf8(details.child_value("label"));
            QString unit = QString::fromUtf8(details.child_value("unit")).toLower();
            bool ohms = unit.startsWith("ohm") || unit == "ω";
            m_stream->names << (name.isEmpty() ? QString("CH%1").arg(i + 1) : name);
            m_stream->toKiloOhms << (ohms ? 0.001 : 1.0);
            details = details.next_sibling("channel");
        }
        m_stream->inlet->open_stream(5.0);
        return true;
    }
    return false;
}

QStringList ImpedancePanel::channelNames() const {
    return m_stream->names;
}

void ImpedancePanel::stop() {
    if (m_timer) killTimer(m_timer);
    m_timer = 0;
    m_stream.reset();
    m_connectButton->setText("Connect");
}

void ImpedancePanel::timerEvent(QTimerEvent *) {
    try {
        std::vector<std::vector<double>> samples;
        std::vector<double> times;
        m_stream->inlet->pull_chunk(samples, times);
        m_seconds += 0.5;
        if (samples.empty()) return;
        QVector<double> kiloOhms;
        for (int i = 0; i < m_stream->names.size(); ++i)
            kiloOhms << samples.back()[i] * m_stream->toKiloOhms[i];
        addValues(kiloOhms);
    } catch (const std::exception &e) {
        stop();
        m_summary->setText(QString("The stream stopped: ") + e.what());
    }
}

#endif

ImpedancePanel::~ImpedancePanel() = default;
