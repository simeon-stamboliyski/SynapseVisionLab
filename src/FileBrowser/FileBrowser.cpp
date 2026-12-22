#include "FileBrowser.h"
#include "../DataModels/EEGData.h"
#include "../FileHandlers/EEGFileHandler.h"
#include "../Utils/Busy.h"
#include <QFileDialog>
#include <QFileSystemModel>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSettings>
#include <QTreeView>
#include <QVBoxLayout>
#include <algorithm>

FileBrowser::FileBrowser(QWidget *parent) : QWidget(parent) {
    m_files = new QFileSystemModel(this);
    m_files->setNameFilters(EEGFileHandler::filePatterns());
    m_files->setNameFilterDisables(false);

    m_tree = new QTreeView;
    m_tree->setModel(m_files);
    m_tree->hideColumn(2);
    m_tree->hideColumn(3);
    m_folder = new QLabel;
    m_folder->setWordWrap(true);
    m_picture = new QLabel;
    m_picture->setAlignment(Qt::AlignCenter);
    m_details = new QLabel("Select a file and press Preview.");
    m_details->setWordWrap(true);

    QPushButton *folderButton = new QPushButton("Folder...");
    QPushButton *previewButton = new QPushButton("Preview");
    QPushButton *openButton = new QPushButton("Open");
    connect(folderButton, &QPushButton::clicked, this, &FileBrowser::chooseFolder);
    connect(previewButton, &QPushButton::clicked, this, &FileBrowser::showPreview);
    connect(openButton, &QPushButton::clicked, this, &FileBrowser::openSelected);
    connect(m_tree, &QTreeView::doubleClicked, this, &FileBrowser::openSelected);

    m_tree->setToolTip("Double-click a file to open it");
    folderButton->setToolTip("Chooses which folder to show");
    previewButton->setToolTip("Shows the start of the selected file without opening it");
    openButton->setToolTip("Opens the selected file");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(folderButton);
    buttons->addWidget(previewButton);
    buttons->addWidget(openButton);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_folder);
    layout->addWidget(m_tree, 1);
    layout->addWidget(m_picture);
    layout->addWidget(m_details);
    layout->addLayout(buttons);

    setFolder(QSettings().value("browserFolder", QDir::homePath()).toString());
}

void FileBrowser::setFolder(const QString &folder) {
    m_folder->setText(folder);
    m_tree->setRootIndex(m_files->setRootPath(folder));
    QSettings().setValue("browserFolder", folder);
}

void FileBrowser::chooseFolder() {
    QString folder = QFileDialog::getExistingDirectory(this, "Folder of EEG files", m_folder->text(),
                                                       QFileDialog::DontUseNativeDialog);
    if (!folder.isEmpty()) setFolder(folder);
}

QString FileBrowser::selectedFile() const {
    QModelIndex index = m_tree->currentIndex();
    return index.isValid() && !m_files->isDir(index) ? m_files->filePath(index) : QString();
}

void FileBrowser::openSelected() {
    if (!selectedFile().isEmpty()) emit openRequested(selectedFile());
}

static QPixmap drawPreview(const EEGData &data, const QSize &size, const QColor &color) {
    QPixmap picture(size);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setPen(color);
    int rows = qMin(8, data.channelCount());
    double rowHeight = double(size.height()) / qMax(1, rows);
    for (int row = 0; row < rows; ++row) {
        const EEGChannel &channel = data.channel(row);
        const QVector<double> part = channel.data.mid(0, int(10 * channel.samplingRate));
        if (part.size() < 2) continue;
        auto range = std::minmax_element(part.begin(), part.end());
        double low = *range.first;
        double height = qMax(1e-9, *range.second - low);
        QPolygonF line;
        for (int i = 0; i < part.size(); ++i) {
            double x = double(i) / (part.size() - 1) * size.width();
            double y = (row + 1 - (part[i] - low) / height) * rowHeight;
            line << QPointF(x, y);
        }
        painter.drawPolyline(line);
    }
    return picture;
}

void FileBrowser::showPreview() {
    QString path = selectedFile();
    if (path.isEmpty()) return;
    EEGData data;
    bool loaded = false;
    runBusy(window(), "Reading the file...", [&] { loaded = data.loadFromFile(path); });
    if (!loaded) {
        m_picture->clear();
        m_details->setText("This file could not be read.");
        return;
    }
    QSize size(qMax(200, width() - 30), 160);
    m_picture->setPixmap(drawPreview(data, size, palette().color(QPalette::Text)));
    m_details->setText(QString("%1 channels, %2 Hz, %3 s, %4 events")
                           .arg(data.channelCount())
                           .arg(data.maxSamplingRate())
                           .arg(data.duration(), 0, 'f', 1)
                           .arg(data.events().size()));
}
