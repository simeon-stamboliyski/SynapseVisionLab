#include "EpochDialog.h"
#include "../Core/Epochs.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QtCharts>

QT_CHARTS_USE_NAMESPACE

EpochDialog::EpochDialog(EEGData *data, QWidget *parent) : QDialog(parent) {
    setWindowTitle("Epochs / ERP");
    resize(900, 600);

    QComboBox *labelCombo = new QComboBox;
    for (const EEGEvent &ev : data->events())
        if (labelCombo->findText(ev.label) < 0) labelCombo->addItem(ev.label);
    QDoubleSpinBox *tminSpin = new QDoubleSpinBox;
    tminSpin->setRange(-10, 0);
    tminSpin->setSingleStep(0.1);
    tminSpin->setValue(-0.2);
    QDoubleSpinBox *tmaxSpin = new QDoubleSpinBox;
    tmaxSpin->setRange(0, 10);
    tmaxSpin->setSingleStep(0.1);
    tmaxSpin->setValue(0.8);
    QCheckBox *baselineCheck = new QCheckBox("Baseline correction");
    baselineCheck->setChecked(true);
    QPushButton *computeButton = new QPushButton("Compute");
    QLabel *countLabel = new QLabel;

    labelCombo->setToolTip("Which event to average around");
    tminSpin->setToolTip("Start of the time around each event. 0 is the event itself");
    tmaxSpin->setToolTip("End of the time around each event");
    baselineCheck->setToolTip("Sets the average before the event to zero");
    computeButton->setToolTip("Averages again with these settings");
    QHBoxLayout *controls = new QHBoxLayout;
    controls->addWidget(new QLabel("Event:"));
    controls->addWidget(labelCombo);
    controls->addWidget(new QLabel("From (s):"));
    controls->addWidget(tminSpin);
    controls->addWidget(new QLabel("To (s):"));
    controls->addWidget(tmaxSpin);
    controls->addWidget(baselineCheck);
    controls->addWidget(computeButton);
    controls->addWidget(countLabel);
    controls->addStretch();

    QChartView *chartView = new QChartView;
    chartView->setRenderHint(QPainter::Antialiasing);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(controls);
    layout->addWidget(chartView);

    auto compute = [=] {
        Epochs ep = extractEpochs(*data, labelCombo->currentText(), tminSpin->value(),
                                  tmaxSpin->value(), baselineCheck->isChecked());
        QVector<QVector<double>> avg = ep.average();
        countLabel->setText(QString("%1 epochs").arg(ep.trials.size()));
        QChart *chart = new QChart;
        chart->legend()->setVisible(false);
        chart->setTitle(QString("Average of %1 epochs around \"%2\", one line per channel")
                            .arg(ep.trials.size()).arg(labelCombo->currentText()));
        for (const QVector<double> &ch : avg) {
            QLineSeries *series = new QLineSeries;
            for (int s = 0; s < ch.size(); ++s)
                series->append(ep.tmin + s / ep.samplingRate, ch[s]);
            chart->addSeries(series);
        }
        chart->createDefaultAxes();
        if (!chart->axes(Qt::Horizontal).isEmpty()) {
            chart->axes(Qt::Horizontal).first()->setTitleText("Time (s)");
            chart->axes(Qt::Vertical).first()->setTitleText("µV");
        }
        QChart *old = chartView->chart();
        chartView->setChart(chart);
        delete old;
    };
    connect(computeButton, &QPushButton::clicked, this, compute);
    if (labelCombo->count() > 0) compute();
}
