#pragma once
#include <QDialog>

class EEGData;
class QComboBox;
class QLabel;
class QListWidget;
class QTextEdit;

class GuidedDialog : public QDialog {
public:
    explicit GuidedDialog(EEGData *data, QWidget *parent = nullptr);

private:
    void createLayout();
    void showGoal();
    void showSteps(const QString &text);
    QString chosenSteps() const;
    void saveSteps();
    void loadSteps();
    void run();

    EEGData *m_data;
    QComboBox *m_goal;
    QLabel *m_explain;
    QListWidget *m_steps;
    QTextEdit *m_log;
};
