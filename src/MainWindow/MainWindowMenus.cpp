#include "MainWindow.h"
#include "../AnalysisDialog/AnalysisDialog.h"
#include "../ChannelDialog/ChannelDialog.h"
#include "../Core/Batch.h"
#include "../EpochDialog/EpochDialog.h"
#include "../EventTable/EventTable.h"
#include "../FileBrowser/FileBrowser.h"
#include "../GridDialog/GridDialog.h"
#include "../GuidedDialog/GuidedDialog.h"
#include "../Impedance/ImpedancePanel.h"
#include "../Live/LslStream.h"
#include "../ScriptDialog/ScriptDialog.h"
#include "../ShortcutsDialog/ShortcutsDialog.h"
#include "../Utils/Busy.h"
#include "../Utils/Theme.h"
#include <QFileDialog>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>

bool MainWindow::hasData() {
    if (!m_eegData->isEmpty()) return true;
    QMessageBox::information(this, "No recording", "Open a recording first.");
    return false;
}

void MainWindow::addFileActions(QMenu *menu) {
    QMenu *recent = menu->addMenu("Open &recent");
    m_offWhileLive << recent->menuAction();
    connect(recent, &QMenu::aboutToShow, this, [this, recent] {
        recent->clear();
        const QStringList files = QSettings().value("recentFiles").toStringList();
        for (const QString &path : files) recent->addAction(path, this, [this, path] { openFile(path); });
        if (files.isEmpty()) recent->addAction("No files yet")->setEnabled(false);
    });
    m_offWhileLive << menu->addAction("Export to &BIDS...", this, &MainWindow::exportBids);
}

void MainWindow::rememberFile(const QString &filePath) {
    QSettings settings;
    QStringList files = settings.value("recentFiles").toStringList();
    files.removeAll(filePath);
    files.prepend(filePath);
    settings.setValue("recentFiles", QStringList(files.mid(0, 10)));
}

bool MainWindow::completeFileName(QString &filePath, const QString &filter) {
    if (!QFileInfo(filePath).suffix().isEmpty()) return true;
    QString type = filter.section("(*", 1).section(')', 0, 0);
    filePath += type.startsWith('.') ? type : ".edf";
    if (!QFile::exists(filePath)) return true;
    return QMessageBox::question(this, "Confirm Save", filePath + " exists. Replace it?") == QMessageBox::Yes;
}

void MainWindow::exportBids() {
    if (!hasData()) return;
    bool ok = false;
    QString subject = QInputDialog::getText(this, "Export to BIDS", "Number or code of the person:",
                                            QLineEdit::Normal, "01", &ok);
    if (!ok) return;
    QString task = QInputDialog::getText(this, "Export to BIDS", "What the person did, in one word:",
                                         QLineEdit::Normal, "rest", &ok);
    if (!ok) return;
    QString folder = QFileDialog::getExistingDirectory(this, "Folder of the BIDS dataset", QDir::homePath(),
                                                       QFileDialog::DontUseNativeDialog);
    if (folder.isEmpty()) return;
    QVariantMap args = {{"folder", folder}, {"subject", subject}, {"task", task}};
    try {
        PythonBridge::Result result;
        runBusy(this, "Exporting...", [&] { result = PythonBridge::run("files.export_bids", *m_eegData, args); });
        QMessageBox::information(this, "Export to BIDS", result.text);
    } catch (const std::exception &e) {
        QMessageBox::warning(this, "Export to BIDS", e.what());
    }
}

void MainWindow::addViewActions(QMenu *menu) {
    menu->addSeparator();
    QAction *overlay = menu->addAction("&Overlay channels");
    overlay->setCheckable(true);
    overlay->setShortcut(QKeySequence("Ctrl+Shift+O"));
    connect(overlay, &QAction::toggled, m_chartView, &EEGChartView::setOverlay);

    QMenu *groups = menu->addMenu("Show &group");
    connect(groups, &QMenu::aboutToShow, this, [this, groups] { listGroups(groups); });

    QAction *channels = menu->addAction("&Channel names, colors and notes...", this, [this] {
        if (hasData()) ChannelDialog(m_eegData, this).exec();
    });
    channels->setShortcut(QKeySequence("Ctrl+K"));

    menu->addSeparator();
    menu->addAction("G&rid...", this, [this] { GridDialog(m_chartView, this).exec(); });
    m_chartView->setGrid(savedGrid());

    QAction *dark = menu->addAction("&Dark theme");
    dark->setCheckable(true);
    dark->setShortcut(QKeySequence("Ctrl+D"));
    connect(dark, &QAction::toggled, this, [this](bool on) {
        applyTheme(on);
        m_chartView->setDark(on);
        QSettings().setValue("dark", on);
    });
    applyTheme(false);
    dark->setChecked(QSettings().value("dark").toBool());
}

static QString groupOf(const EEGChannel &channel) {
    return channel.group.isEmpty() ? headRegion(channel.label) : channel.group;
}

void MainWindow::listGroups(QMenu *menu) {
    menu->clear();
    menu->addAction("All channels", this, [this] { showGroup(""); });
    menu->addSeparator();
    QStringList names;
    for (const EEGChannel &channel : m_eegData->channels()) names << groupOf(channel);
    names.removeDuplicates();
    for (const QString &name : names) menu->addAction(name, this, [this, name] { showGroup(name); });
}

void MainWindow::showGroup(const QString &name) {
    QVector<int> channels;
    for (int i = 0; i < m_eegData->channelCount(); ++i) {
        if (name.isEmpty() || groupOf(m_eegData->channel(i)) == name) channels << i;
    }
    m_chartView->setVisibleChannels(channels);
    updateChannelList();
}

void MainWindow::addToolActions(QMenu *menu) {
    m_actGuided = new QAction("&Guided processing...", this);
    m_actGuided->setShortcut(QKeySequence("Ctrl+G"));
    connect(m_actGuided, &QAction::triggered, this, [this] {
        if (hasData()) GuidedDialog(m_eegData, this).exec();
    });
    menu->insertAction(m_actStatistics, m_actGuided);
    m_actStatistics->setShortcut(QKeySequence("Ctrl+I"));

    QAction *epochs = menu->addAction("&Epochs / ERP...", this, [this] { EpochDialog(m_eegData, this).exec(); });
    QAction *batch = menu->addAction("&Batch process folder...", this, &MainWindow::processFolder);
    QAction *script = menu->addAction("&Python script...", this, [this] {
        if (hasData()) ScriptDialog(m_eegData, this).exec();
    });
    epochs->setShortcut(QKeySequence("Ctrl+E"));
    batch->setShortcut(QKeySequence("Ctrl+B"));
    script->setShortcut(QKeySequence("Ctrl+P"));
    m_offWhileLive << m_actGuided << epochs << script;
}

void MainWindow::processFolder() {
    QString in = QFileDialog::getExistingDirectory(this, "Folder of EEG files", QDir::homePath(),
                                                   QFileDialog::DontUseNativeDialog);
    if (in.isEmpty()) return;
    QString help = "Steps, separated by commas:\n\n"
                   "bandpass:low:high, notch:hz, drift:hz, resample:hz, gain:x, offset:x, normalize, removedc\n"
                   "avgref, rest, bipolar, laplacian, montage:transverse, montage:circle, reference:Cz\n"
                   "badchannels, ica, asr, markartifacts, cutbad, fillbad, wavelet, pca, script:file.py\n";
    QString text = QInputDialog::getText(this, "Batch process", help, QLineEdit::Normal,
                                         "badchannels,ica,bandpass:1:40");
    if (text.isEmpty()) return;
    StepList steps = parseSteps(text);
    if (steps.empty()) {
        QMessageBox::warning(this, "Batch process", "Unknown step in: " + text);
        return;
    }

    QString out = in + "/processed";
    QVector<BatchResult> results;
    runBusy(this, "Processing folder...", [&] { results = runBatch(in, out, steps); });
    int saved = 0;
    QString failed;
    for (const BatchResult &result : results) {
        if (result.ok) ++saved;
        else failed += "\n" + result.file + ": " + result.error;
    }
    QString summary = QString("%1 of %2 files saved to %3").arg(saved).arg(results.size()).arg(out);
    QMessageBox::information(this, "Batch process", summary + failed);
}

struct ProcessingCommand {
    const char *title, *step, *question;
    double standard, low, high;
};

static const ProcessingCommand processingCommands[] = {
    {"Change &sampling rate...", "resample", "New sampling rate (Hz):", 250, 1, 20000},
    {"Remove slow &drift...", "drift", "Remove everything slower than (Hz):", 0.5, 0.01, 10},
    {"&Wavelet denoising...", "wavelet", "Strength (1 is normal):", 1, 0.1, 5},
    {"&PCA noise reduction...", "pca", "How much of the signal to keep (%):", 99, 50, 99.99},
    {"Repair &bad channels", "badchannels", "", 0, 0, 0},
    {"Remove blinks, muscle and &heartbeat", "ica", "", 0, 0, 0},
    {"Repair short b&ursts", "asr", "", 0, 0, 0},
    {"&Mark artifacts", "markartifacts", "", 0, 0, 0},
    {"&Cut out bad segments", "cutbad", "", 0, 0, 0},
    {"&Fill in bad segments", "fillbad", "", 0, 0, 0}};

static const QVector<QPair<QString, QString>> montageCommands = {
    {"&REST (neutral reference)", "rest"},
    {"Linked &ears (A1 + A2)", "reference:A1+A2"},
    {"Linked &mastoids (M1 + M2)", "reference:M1+M2"},
    {"&Cz reference", "reference:Cz"},
    {"&Transverse pairs (left to right)", "montage:transverse"},
    {"Circle &around the head", "montage:circle"}};

void MainWindow::createProcessingMenu() {
    QMenu *menu = menuBar()->addMenu("P&rocessing");
    m_offWhileLive << menu->menuAction();
    for (const ProcessingCommand &command : processingCommands) {
        QAction *action = menu->addAction(command.title, this, [this, command] {
            if (!hasData()) return;
            QString step = command.step;
            if (*command.question) {
                bool ok = false;
                double number = QInputDialog::getDouble(this, "Processing", command.question, command.standard,
                                                        command.low, command.high, 2, &ok);
                if (!ok) return;
                step += ":" + QString::number(number);
            }
            runSteps(step);
        });
        if (QString(command.step) == "markartifacts") action->setShortcut(QKeySequence("Ctrl+Shift+M"));
    }

    QMenu *montages = menu->addMenu("Mo&ntage templates");
    for (const auto &command : montageCommands)
        montages->addAction(command.first, this, [this, command] { runSteps(command.second); });
    montages->addAction("&Your own pairs...", this, [this] {
        QString pairs = QInputDialog::getText(this, "Montage", "Pairs of electrodes, with spaces between them:",
                                              QLineEdit::Normal, "Fp1-F3 F3-C3 C3-P3 P3-O1");
        if (!pairs.isEmpty()) runSteps("montage:" + pairs);
    });
}

void MainWindow::runSteps(const QString &text) {
    if (!hasData()) return;
    StepList steps = parseSteps(text);
    if (steps.empty()) return;
    std::unique_ptr<EEGData> work(m_eegData->clone());
    QStringList reports;
    try {
        for (const auto &step : steps) {
            runBusy(this, step->name() + "...", [&] { step->apply(*work, {}); });
            reports << (step->report().isEmpty() ? step->name() + ": done." : step->report());
        }
    } catch (const std::exception &e) {
        QMessageBox::warning(this, "Processing", QString("Nothing was changed. ") + e.what());
        return;
    }
    m_eegData->copyFrom(work.get());
    m_chartView->setTimeRange(m_chartView->currentStartTime(), m_chartView->currentDuration());
    QMessageBox::information(this, "Processing", reports.join("\n"));
}

void MainWindow::createAnalysisMenu() {
    const QVector<QPair<QString, QString>> analyses = {
        {"&Quality report...", "quality"},
        {"&Power spectrum (PSD)...", "spectrum"},
        {"&Head maps...", "head_maps"},
        {"&3D head map...", "head_maps_3d"},
        {"&Response to an event (ERP)...", "erp"},
        {"&Grand average over recordings...", "grand_average"},
        {"Rhythms &around an event (ERSP / ITC)...", "time_frequency"},
        {"&Connectivity...", "connectivity"}};
    QMenu *menu = menuBar()->addMenu("&Analysis");
    m_offWhileLive << menu->menuAction();
    for (int i = 0; i < analyses.size(); ++i) {
        QString function = analyses[i].second;
        QAction *action = menu->addAction(analyses[i].first, this, [this, function] {
            if (hasData()) AnalysisDialog(m_eegData, function, this).exec();
        });
        action->setShortcut(QKeySequence(QString("Ctrl+%1").arg(i + 1)));
    }
}

void MainWindow::createLiveMenu() {
    m_live = new LslStream(this);
    m_actLive = menuBar()->addMenu("&Live")->addAction("", this, &MainWindow::onLiveToggle);
    m_actLive->setObjectName("live");
    m_actLive->setShortcut(QKeySequence("Ctrl+L"));
    m_actLive->setText("&Start live stream (LSL)...");
    connect(m_live, &LslStream::updated, this, &MainWindow::onLiveData);
    connect(m_live, &LslStream::stopped, this, [this](const QString &reason) {
        setLive(false);
        QMessageBox::warning(this, "Live stream", "The stream stopped: " + reason);
    });
}

void MainWindow::onLiveData() {
    QSignalBlocker blockStart(m_timeStartSpin);
    QSignalBlocker blockDuration(m_timeDurationSpin);
    m_chartView->setTimeRange(m_eegData->duration(), 10.0);
    updateStatusBar();
}

void MainWindow::onLiveToggle() {
    if (m_live->isRunning()) {
        m_live->stop();
        setLive(false);
        return;
    }
    if (!LslStream::available()) {
        QMessageBox::information(this, "Live stream", "This version of the app was built without liblsl.");
        return;
    }
    try {
        if (!startLive()) return;
    } catch (const std::exception &e) {
        QMessageBox::warning(this, "Live stream", e.what());
        return;
    }
    m_currentFilePath.clear();
    setWindowTitle("EEG Data Processor - Live");
    m_chartView->selectAllChannels();
    setLive(true);
}

bool MainWindow::startLive() {
    QStringList names;
    runBusy(this, "Looking for streams...", [&] { names = m_live->find(); });
    if (names.isEmpty()) {
        QMessageBox::information(this, "Live stream",
                                 "No stream found. Check that the amplifier's LSL app is running on this network.");
        return false;
    }
    bool ok = false;
    QString name = QInputDialog::getItem(this, "Live stream", "Stream (replaces the open recording):",
                                         names, 0, false, &ok);
    if (!ok) return false;
    m_live->start(names.indexOf(name), m_eegData);
    return true;
}

void MainWindow::setLive(bool on) {
    m_actLive->setText(on ? "&Stop live stream" : "&Start live stream (LSL)...");
    m_actOpen->setEnabled(!on);
    m_processingWidget->setEnabled(!on);
    for (QAction *action : m_offWhileLive) {
        if (action->menu()) action->menu()->setEnabled(!on);
        else action->setEnabled(!on);
    }
    updateChannelList();
    updateStatusBar();
}

void MainWindow::createHelpMenu() {
    QMenu *menu = menuBar()->addMenu("&Help");
    QAction *keys = menu->addAction("&Keyboard shortcuts...", this, [this] { ShortcutsDialog(menuBar(), this).exec(); });
    keys->setShortcut(QKeySequence("F1"));
}

void MainWindow::addToolTips() {
    const QVector<QPair<QString, QString>> buttonTips = {
        {"Apply Filter", "Keeps only the frequencies between Low Cut and High Cut, in the chosen channel"},
        {"Apply Gain", "Multiplies the chosen channel by the gain"},
        {"Apply Offset", "Moves the chosen channel up or down"},
        {"Normalize", "Rescales the chosen channel to run from 0 to 1. The µV values are lost"},
        {"Remove DC", "Centers the chosen channel on zero"},
        {"Apply Notch Filter", "Removes power line hum. You see a preview first"},
        {"Apply Montage", "Changes what every channel is compared with"},
        {"Reset Montage", "Loads the recording again from the file, so all changes since then are lost"},
        {"Update Display", "Applies the time and scale settings above to the chart"},
        {"Show Power Spectrum", "How strong each frequency is in the chosen channel"},
        {"Show Band Powers", "How strong delta, theta, alpha, beta and gamma are"},
        {"Show Spectrogram", "How the frequencies change over time"}};
    for (QPushButton *button : m_processingWidget->findChildren<QPushButton*>()) {
        for (const auto &tip : buttonTips) {
            if (button->text() == tip.first) button->setToolTip(tip.second);
        }
    }
    m_channelSelectSpin->setToolTip("The channel that the buttons below work on. It is drawn in yellow");
    m_filterTypeCombo->setToolTip("Bandpass keeps the frequencies between the two limits");
    m_lowCutSpin->setToolTip("Slower waves than this are removed");
    m_highCutSpin->setToolTip("Faster waves than this are removed");
    m_gainSpin->setToolTip("2 makes the signal twice as large, 0.5 half as large");
    m_offsetSpin->setToolTip("How far to move the signal up, or down if it is negative");
    m_notchFreqCombo->setToolTip("The power line frequency of the country you recorded in");
    m_montageCombo->setToolTip("What every channel is compared with. More are in the Processing menu");
    m_timeStartSpin->setToolTip("First second you see on the chart");
    m_timeDurationSpin->setToolTip("How many seconds you see at once (scroll on the chart)");
    m_verticalScaleSpin->setToolTip("Makes the waves taller (Ctrl + scroll on the chart)");
    m_offsetScaleSpin->setToolTip("Space between the channels (Shift + scroll on the chart)");
    m_channelList->setToolTip("Tick the channels you want to see");
}

QDockWidget *MainWindow::addPanel(const QString &title, QWidget *content) {
    QDockWidget *dock = new QDockWidget(title, this);
    dock->setWidget(content);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
    findChild<QMenu*>("panelsMenu")->addAction(dock->toggleViewAction());
    m_panelToolBar->addAction(dock->toggleViewAction());
    return dock;
}

void MainWindow::createPanels() {
    EventTable *events = new EventTable(m_eegData);
    connect(events, &EventTable::eventClicked, this, [this](double time) {
        m_chartView->setTimeRange(qMax(0.0, time - 1.0), m_chartView->currentDuration());
    });
    connect(events, &EventTable::addRequested, this, [this] {
        m_eegData->addEvent({m_chartView->currentStartTime(), 0.0, "New event"}, true);
    });
    connect(m_chartView, &EEGChartView::segmentMarked, this, [this](double start, double end) {
        m_eegData->addEvent({start, end - start, "BAD_manual"}, true);
    });
    addPanel("Events", events);

    FileBrowser *files = new FileBrowser;
    connect(files, &FileBrowser::openRequested, this, &MainWindow::openFile);
    addPanel("Files", files)->hide();
    addPanel("Impedance", new ImpedancePanel)->hide();
}

void MainWindow::setupLayout() {
    setDockNestingEnabled(true);
    for (QToolBar *bar : findChildren<QToolBar*>()) bar->setObjectName(bar->windowTitle());
    for (QDockWidget *dock : findChildren<QDockWidget*>()) dock->setObjectName(dock->windowTitle());
    addToolTips();
    ShortcutsDialog::restore(menuBar());

    QByteArray standard = saveState();
    QMenu *menu = findChild<QMenu*>("panelsMenu");
    menu->addSeparator();
    menu->addAction("&Reset layout", this, [this, standard] { restoreState(standard); });
    menu->addAction("&Save this layout...", this, &MainWindow::saveLayout);
    QMenu *layouts = menu->addMenu("My &layouts");
    connect(layouts, &QMenu::aboutToShow, this, [this, layouts] { listLayouts(layouts); });

    restoreGeometry(QSettings().value("geometry").toByteArray());
    restoreState(QSettings().value("layout").toByteArray());
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
        QSettings().setValue("geometry", saveGeometry());
        QSettings().setValue("layout", saveState());
    });
}

void MainWindow::saveLayout() {
    QString name = QInputDialog::getText(this, "Save layout", "Name of this layout:").remove('/').trimmed();
    if (!name.isEmpty()) QSettings().setValue("layouts/" + name, saveState());
}

void MainWindow::listLayouts(QMenu *menu) {
    menu->clear();
    QSettings settings;
    settings.beginGroup("layouts");
    const QStringList names = settings.childKeys();
    for (const QString &name : names) {
        QByteArray layout = settings.value(name).toByteArray();
        menu->addAction(name, this, [this, layout] { restoreState(layout); });
    }
    if (names.isEmpty()) {
        menu->addAction("None saved yet")->setEnabled(false);
        return;
    }
    menu->addSeparator();
    menu->addAction("&Delete a layout...", this, [this, names] {
        bool ok = false;
        QString name = QInputDialog::getItem(this, "Delete layout", "Layout:", names, 0, false, &ok);
        if (ok) QSettings().remove("layouts/" + name);
    });
}
