#include "ScriptDialog.h"
#include "../Core/PythonBridge.h"
#include "../DataModels/EEGData.h"
#include "../Utils/Busy.h"
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

static const char *EXAMPLE =
    "# raw is the open recording (an MNE Raw object). mne, np and plt are ready to use.\n"
    "print(raw.info[\"sfreq\"], \"Hz,\", len(raw.ch_names), \"channels\")\n"
    "\n"
    "raw.filter(1, 40)\n"
    "raw.plot_psd(show=False)\n";

ScriptDialog::ScriptDialog(EEGData *data, QWidget *parent) : QDialog(parent), m_data(data) {
    setWindowTitle("Python script");
    resize(1100, 720);

    m_code = new QPlainTextEdit(QSettings().value("script", EXAMPLE).toString());
    m_code->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_output = new QPlainTextEdit;
    m_output->setReadOnly(true);
    m_output->setPlaceholderText("What the script prints appears here, and its last figure above.");
    m_picture = new QLabel;
    m_picture->setAlignment(Qt::AlignCenter);
    m_picture->setMinimumWidth(480);

    QPushButton *openButton = new QPushButton("Open...");
    QPushButton *saveButton = new QPushButton("Save...");
    QPushButton *runButton = new QPushButton("Run");
    m_keepButton = new QPushButton("Keep the changes to the recording");
    m_keepButton->setEnabled(false);
    connect(openButton, &QPushButton::clicked, this, &ScriptDialog::openScript);
    connect(saveButton, &QPushButton::clicked, this, &ScriptDialog::saveScript);
    connect(runButton, &QPushButton::clicked, this, &ScriptDialog::run);
    connect(m_keepButton, &QPushButton::clicked, this, &ScriptDialog::keepChanges);

    m_code->setToolTip("Your Python code. The open recording is called raw");
    openButton->setToolTip("Opens a script from a .py file");
    saveButton->setToolTip("Saves this script to a .py file");
    runButton->setToolTip("Runs the script on a copy of the recording");
    m_keepButton->setToolTip("Puts what the script changed into the open recording");
    QVBoxLayout *results = new QVBoxLayout;
    results->addWidget(m_picture, 1);
    results->addWidget(m_output, 1);
    QHBoxLayout *middle = new QHBoxLayout;
    middle->addWidget(m_code, 1);
    middle->addLayout(results, 1);
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(openButton);
    buttons->addWidget(saveButton);
    buttons->addStretch();
    buttons->addWidget(m_keepButton);
    buttons->addWidget(runButton);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(middle);
    layout->addLayout(buttons);
}

ScriptDialog::~ScriptDialog() {
    QSettings().setValue("script", m_code->toPlainText());
}

void ScriptDialog::openScript() {
    QString path = QFileDialog::getOpenFileName(this, "Open script", QDir::homePath(), "Python (*.py)",
                                                nullptr, QFileDialog::DontUseNativeDialog);
    if (path.isEmpty()) return;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) m_code->setPlainText(QString::fromUtf8(file.readAll()));
}

void ScriptDialog::saveScript() {
    QString path = QFileDialog::getSaveFileName(this, "Save script", QDir::homePath() + "/script.py",
                                                "Python (*.py)", nullptr, QFileDialog::DontUseNativeDialog);
    if (path.isEmpty()) return;
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) file.write(m_code->toPlainText().toUtf8());
    else QMessageBox::warning(this, "Save script", "Could not write " + path);
}

void ScriptDialog::run() {
    m_changed.reset(m_data->clone());
    m_keepButton->setEnabled(false);
    m_picture->clear();
    QVariantMap args = {{"code", m_code->toPlainText()}};
    try {
        PythonBridge::Result result;
        runBusy(this, "Running your script...", [&] {
            result = PythonBridge::run("script.run_script", *m_data, args, m_changed.get());
        });
        m_output->setPlainText(result.text);
        m_keepButton->setEnabled(result.changed);
        if (result.png.isEmpty()) return;
        QPixmap picture;
        picture.loadFromData(result.png);
        m_picture->setPixmap(picture.scaled(m_picture->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } catch (const std::exception &e) {
        m_output->setPlainText(e.what());
    }
}

void ScriptDialog::keepChanges() {
    m_data->copyFrom(m_changed.get());
    m_keepButton->setEnabled(false);
    m_output->appendPlainText("\nThe open recording now has these changes. Your file is not changed until you save.");
}
