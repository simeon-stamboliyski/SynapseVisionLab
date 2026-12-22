#include "AnalysisDialog.h"
#include "../DataModels/EEGData.h"
#include "../FileHandlers/EEGFileHandler.h"
#include "../Utils/Busy.h"
#include "../Utils/TableExport.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPrinter>
#include <QPushButton>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>

struct Analysis {
    const char *function, *name, *explain;
};

static const Analysis analyses[] = {
    {"quality", "Quality report",
     "Checks how clean the recording is: bad electrodes, disturbed moments and power line hum."},
    {"spectrum", "Power spectrum (PSD)",
     "Shows how strong each speed of brain activity is, from slow (delta) to fast (gamma)."},
    {"head_maps", "Head maps",
     "Shows where on the head each rhythm is strongest."},
    {"head_maps_3d", "3D head map",
     "Shows one rhythm on a round head, seen from four sides."},
    {"erp", "Response to an event (ERP)",
     "Averages the signal around every event, so what the brain does each time stays and the rest fades out."},
    {"grand_average", "Grand average over recordings",
     "Averages the response of several recordings, so every recording counts equally. "
     "The open recording is always included."},
    {"time_frequency", "Rhythms around an event (ERSP / ITC)",
     "Shows which rhythms get stronger or weaker after an event, "
     "and whether they do so at the same moment every time."},
    {"connectivity", "Connectivity",
     "Shows which electrodes rise and fall together in one rhythm."}};

AnalysisDialog::AnalysisDialog(EEGData *data, const QString &function, QWidget *parent)
    : QDialog(parent), m_data(data) {
    setWindowTitle("Analysis");
    resize(1050, 760);
    createInputs();
    createLayout();

    connect(m_filesButton, &QPushButton::clicked, this, &AnalysisDialog::chooseFiles);
    connect(m_runButton, &QPushButton::clicked, this, &AnalysisDialog::run);
    connect(m_saveButton, &QPushButton::clicked, this, &AnalysisDialog::save);
    m_analysis->setCurrentIndex(qMax(0, m_analysis->findData(function)));
    connect(m_analysis, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &AnalysisDialog::showInputs);
    showInputs();
    if (function != "grand_average") QTimer::singleShot(0, this, &AnalysisDialog::run);
}

static QDoubleSpinBox *secondsBox(double low, double high) {
    QDoubleSpinBox *box = new QDoubleSpinBox;
    box->setRange(low, high);
    box->setSingleStep(0.1);
    return box;
}

void AnalysisDialog::createInputs() {
    m_analysis = new QComboBox;
    for (const Analysis &analysis : analyses) m_analysis->addItem(analysis.name, analysis.function);

    m_event = new QComboBox;
    m_event->addItem("", "");
    for (const EEGEvent &ev : m_data->events()) {
        bool bad = ev.label.startsWith("BAD", Qt::CaseInsensitive);
        if (!bad && m_event->findText(ev.label) < 0) m_event->addItem(ev.label, ev.label);
    }

    m_channel = new QComboBox;
    m_channel->addItem("Automatic", -1);
    for (int i = 0; i < m_data->channelCount(); ++i) m_channel->addItem(m_data->channel(i).label, i);

    m_from = secondsBox(-10, 0);
    m_to = secondsBox(0.1, 10);

    m_band = new QComboBox;
    m_band->addItems({"Delta", "Theta", "Alpha", "Beta", "Gamma"});
    m_band->setCurrentText("Alpha");
    m_method = new QComboBox;
    m_method->addItems({"Coherence", "Imaginary coherence", "Correlation"});

    m_filesButton = new QPushButton("Choose recordings...");
    m_runButton = new QPushButton("Run");
    m_saveButton = new QPushButton("Save...");
    m_saveButton->setEnabled(false);
    m_analysis->setToolTip("What to calculate");
    m_event->setToolTip("Which event to look at");
    m_channel->setToolTip("The electrode to show. Automatic picks Cz if there is one");
    m_from->setToolTip("Start of the time around each event. 0 is the event itself");
    m_to->setToolTip("End of the time around each event");
    m_band->setToolTip("Speed of the brain rhythm, from slow (delta) to fast (gamma)");
    m_method->setToolTip("How to compare two electrodes");
    m_filesButton->setToolTip("The other recordings to average with the open one");
    m_runButton->setToolTip("Calculates again with these settings");
    m_saveButton->setToolTip("Saves the result as a PDF, a picture or a table");
}

static QWidget *inputRow(const QVector<QPair<QString, QWidget*>> &inputs) {
    QWidget *box = new QWidget;
    QHBoxLayout *row = new QHBoxLayout(box);
    row->setContentsMargins(0, 0, 0, 0);
    for (const auto &input : inputs) {
        row->addWidget(new QLabel(input.first));
        row->addWidget(input.second);
    }
    return box;
}

void AnalysisDialog::createLayout() {
    m_eventBox = inputRow({{"Event:", m_event}, {"Channel:", m_channel}, {"From (s):", m_from}, {"To (s):", m_to}});
    m_bandBox = inputRow({{"Rhythm:", m_band}});
    m_methodBox = inputRow({{"Measure:", m_method}});

    QHBoxLayout *controls = new QHBoxLayout;
    controls->addWidget(m_analysis);
    controls->addWidget(m_filesButton);
    controls->addWidget(m_eventBox);
    controls->addWidget(m_bandBox);
    controls->addWidget(m_methodBox);
    controls->addStretch();
    controls->addWidget(m_runButton);
    controls->addWidget(m_saveButton);

    m_explain = new QLabel;
    m_explain->setWordWrap(true);
    m_picture = new QLabel;
    m_picture->setAlignment(Qt::AlignCenter);
    m_picture->setMinimumSize(400, 300);
    m_text = new QLabel;
    m_text->setWordWrap(true);
    m_text->setTextInteractionFlags(Qt::TextSelectableByMouse);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(controls);
    layout->addWidget(m_explain);
    layout->addWidget(m_picture, 1);
    layout->addWidget(m_text);
}

void AnalysisDialog::setTimes(double from, double to) {
    m_from->setValue(from);
    m_to->setValue(to);
}

void AnalysisDialog::showInputs() {
    QString function = m_analysis->currentData().toString();
    bool average = function == "erp" || function == "grand_average";
    bool rhythms = function == "time_frequency";
    m_explain->setText(analyses[m_analysis->currentIndex()].explain);
    m_eventBox->setVisible(average || rhythms);
    m_bandBox->setVisible(function == "connectivity" || function == "head_maps_3d");
    m_methodBox->setVisible(function == "connectivity");
    m_filesButton->setVisible(function == "grand_average");
    m_event->setItemText(0, average ? "All, compared" : "All together");
    if (average) setTimes(-0.2, 0.8);
    if (rhythms) setTimes(-0.5, 1.5);
}

void AnalysisDialog::chooseFiles() {
    QString patterns = EEGFileHandler::filePatterns().join(' ');
    QStringList files = QFileDialog::getOpenFileNames(this, "Other recordings", QDir::homePath(),
                                                      "EEG Files (" + patterns + ")", nullptr,
                                                      QFileDialog::DontUseNativeDialog);
    if (files.isEmpty()) return;
    m_files = files;
    m_filesButton->setText(QString("%1 recordings chosen...").arg(files.size()));
}

QVariantMap AnalysisDialog::arguments() const {
    QVariantMap args;
    if (!m_eventBox->isHidden()) {
        args["event"] = m_event->currentData();
        args["channel"] = m_channel->currentData();
        args["tmin"] = m_from->value();
        args["tmax"] = m_to->value();
    }
    if (!m_bandBox->isHidden()) args["band"] = m_band->currentText();
    if (!m_methodBox->isHidden()) args["method"] = m_method->currentText();
    if (!m_filesButton->isHidden()) args["paths"] = m_files.join('\n');
    return args;
}

void AnalysisDialog::run() {
    QString function = "analysis." + m_analysis->currentData().toString();
    QVariantMap args = arguments();
    if (args.contains("paths") && m_files.isEmpty()) chooseFiles();
    if (args.contains("paths") && m_files.isEmpty()) return;
    args = arguments();
    try {
        PythonBridge::Result result;
        runBusy(this, "Calculating...", [&] { result = PythonBridge::run(function, *m_data, args); });
        showResult(result);
        m_saveButton->setEnabled(true);
    } catch (const std::exception &e) {
        QMessageBox::warning(this, "Analysis", e.what());
    }
}

void AnalysisDialog::showResult(const PythonBridge::Result &result) {
    m_result = result;
    m_text->setText(result.text);
    QPixmap picture;
    picture.loadFromData(result.png);
    picture.setDevicePixelRatio(devicePixelRatioF());
    QSize size = QSize(1000, 540) * devicePixelRatioF();
    m_picture->setPixmap(picture.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void AnalysisDialog::savePdf(const QString &path) {
    QString text = m_result.text.toHtmlEscaped().replace("\n", "<br>");
    QTextDocument doc;
    doc.addResource(QTextDocument::ImageResource, QUrl("picture"), QImage::fromData(m_result.png));
    doc.setHtml("<p>" + text + "</p><img src='picture' width='480'>");
    QPrinter printer;
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    doc.print(&printer);
}

void AnalysisDialog::save() {
    QString path = QFileDialog::getSaveFileName(this, "Save result", QDir::homePath() + "/result.pdf",
                                                "Report (*.pdf);;Picture (*.png);;Table (*.csv)", nullptr,
                                                QFileDialog::DontUseNativeDialog);
    if (path.isEmpty()) return;
    bool saved = false;
    if (path.endsWith(".pdf")) {
        savePdf(path);
        saved = QFile::exists(path);
    } else if (path.endsWith(".png")) {
        QFile file(path);
        saved = file.open(QIODevice::WriteOnly) && file.write(m_result.png) == m_result.png.size();
    } else {
        saved = writeCsv(path, m_result.header, m_result.rows);
    }
    if (!saved) QMessageBox::warning(this, "Save", "Could not write " + path);
}
