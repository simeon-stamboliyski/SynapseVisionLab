#pragma once
#include <QDialog>
#include <memory>

class EEGData;
class QLabel;
class QPlainTextEdit;
class QPushButton;

class ScriptDialog : public QDialog {
public:
    explicit ScriptDialog(EEGData *data, QWidget *parent = nullptr);
    ~ScriptDialog();

private:
    void openScript();
    void saveScript();
    void run();
    void keepChanges();

    EEGData *m_data;
    std::unique_ptr<EEGData> m_changed;
    QPlainTextEdit *m_code, *m_output;
    QLabel *m_picture;
    QPushButton *m_keepButton;
};
