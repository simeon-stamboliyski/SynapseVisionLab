#include "GuidedDialog.h"
#include "../AnalysisDialog/AnalysisDialog.h"
#include "../Core/StepParser.h"
#include "../Utils/Busy.h"
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

struct Goal {
    const char *name, *explain, *steps, *result;
};

static const Goal goals[] = {
    {"Clean my recording",
     "Removes the most common disturbances, then shows a quality report.",
     "badchannels,ica,asr,bandpass:1:40", "quality"},
    {"See the response to an event",
     "Cleans gently, then averages the signal around your events (ERP).",
     "badchannels,ica,bandpass:0.5:30", "erp"},
    {"Look at brain rhythms",
     "Cleans, then shows where slow and fast rhythms sit on the head.",
     "badchannels,ica,bandpass:1:45", "head_maps"},
    {"See which areas work together",
     "Cleans, then compares every pair of electrodes.",
     "badchannels,ica,bandpass:1:45", "connectivity"}};

GuidedDialog::GuidedDialog(EEGData *data, QWidget *parent) : QDialog(parent), m_data(data) {
    setWindowTitle("Guided processing");
    resize(720, 640);
    createLayout();
    connect(m_goal, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GuidedDialog::showGoal);
    showGoal();
}

void GuidedDialog::createLayout() {
    m_goal = new QComboBox;
    for (const Goal &goal : goals) m_goal->addItem(goal.name);
    m_explain = new QLabel;
    m_explain->setWordWrap(true);
    m_steps = new QListWidget;
    m_steps->setWordWrap(true);
    m_log = new QTextEdit;
    m_log->setReadOnly(true);
    m_log->setPlaceholderText("What each step did will appear here.");

    QPushButton *loadButton = new QPushButton("Load steps...");
    QPushButton *saveButton = new QPushButton("Save steps...");
    QPushButton *runButton = new QPushButton("Run");
    runButton->setDefault(true);
    connect(loadButton, &QPushButton::clicked, this, &GuidedDialog::loadSteps);
    connect(saveButton, &QPushButton::clicked, this, &GuidedDialog::saveSteps);
    connect(runButton, &QPushButton::clicked, this, &GuidedDialog::run);

    m_goal->setToolTip("Pick a goal to get a list of steps that fits it");
    m_steps->setToolTip("Only ticked steps are run, from top to bottom");
    loadButton->setToolTip("Opens a list of steps you saved before");
    saveButton->setToolTip("Saves the ticked steps, so you can use them again");
    runButton->setToolTip("Runs the ticked steps on the open recording, then shows the result");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(loadButton);
    buttons->addWidget(saveButton);
    buttons->addStretch();
    buttons->addWidget(runButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("What do you want to do?"));
    layout->addWidget(m_goal);
    layout->addWidget(m_explain);
    layout->addWidget(new QLabel("Steps, in order. Untick any you don't want:"));
    layout->addWidget(m_steps, 1);
    layout->addWidget(m_log, 1);
    layout->addWidget(new QLabel("Your file on disk is not changed until you save."));
    layout->addLayout(buttons);
}

void GuidedDialog::showGoal() {
    const Goal &goal = goals[m_goal->currentIndex()];
    m_explain->setText(goal.explain);
    showSteps(goal.steps);
}

void GuidedDialog::showSteps(const QString &text) {
    m_steps->clear();
    for (const QString &item : text.split(',', Qt::SkipEmptyParts)) {
        StepList step = parseSteps(item);
        if (step.empty()) {
            QMessageBox::warning(this, "Guided processing", "Unknown step: " + item);
            continue;
        }
        QListWidgetItem *row = new QListWidgetItem(step[0]->name() + "\n" + step[0]->explain(), m_steps);
        row->setData(Qt::UserRole, item.trimmed());
        row->setCheckState(Qt::Checked);
    }
}

QString GuidedDialog::chosenSteps() const {
    QStringList items;
    for (int i = 0; i < m_steps->count(); ++i) {
        const QListWidgetItem *row = m_steps->item(i);
        if (row->checkState() == Qt::Checked) items << row->data(Qt::UserRole).toString();
    }
    return items.join(',');
}

void GuidedDialog::saveSteps() {
    QString path = QFileDialog::getSaveFileName(this, "Save steps", QDir::homePath() + "/pipeline.txt",
                                                "Steps (*.txt)", nullptr, QFileDialog::DontUseNativeDialog);
    if (path.isEmpty()) return;
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) file.write(chosenSteps().toUtf8());
    else QMessageBox::warning(this, "Save steps", "Could not write " + path);
}

void GuidedDialog::loadSteps() {
    QString path = QFileDialog::getOpenFileName(this, "Load steps", QDir::homePath(), "Steps (*.txt)",
                                                nullptr, QFileDialog::DontUseNativeDialog);
    if (path.isEmpty()) return;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) showSteps(QString::fromUtf8(file.readAll()).trimmed());
}

void GuidedDialog::run() {
    m_log->clear();
    std::unique_ptr<EEGData> work(m_data->clone());
    try {
        for (const auto &step : parseSteps(chosenSteps())) {
            runBusy(this, step->name() + "...", [&] { step->apply(*work, {}); });
            QString report = step->report().isEmpty() ? "done." : step->report().toHtmlEscaped();
            m_log->append("<b>" + step->name() + "</b>: " + report);
        }
    } catch (const std::exception &e) {
        m_log->append("<b>Stopped, your recording was not changed.</b> " + QString(e.what()).toHtmlEscaped());
        return;
    }
    m_data->copyFrom(work.get());
    AnalysisDialog(m_data, goals[m_goal->currentIndex()].result, this).exec();
}
