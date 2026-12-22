#pragma once
#include <QWidget>

class EEGData;
class QFileSystemModel;
class QLabel;
class QTreeView;

class FileBrowser : public QWidget {
    Q_OBJECT

public:
    explicit FileBrowser(QWidget *parent = nullptr);

signals:
    void openRequested(const QString &filePath);

private:
    void setFolder(const QString &folder);
    void chooseFolder();
    void openSelected();
    void showPreview();
    QString selectedFile() const;

    QFileSystemModel *m_files;
    QTreeView *m_tree;
    QLabel *m_folder, *m_picture, *m_details;
};
