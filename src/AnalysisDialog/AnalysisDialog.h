#pragma once
#include <QDialog>
#include "../Core/PythonBridge.h"

class EEGData;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

class AnalysisDialog : public QDialog {
public:
    AnalysisDialog(EEGData *data, const QString &function, QWidget *parent = nullptr);

private:
    void createInputs();
    void createLayout();
    void showInputs();
    void setTimes(double from, double to);
    void chooseFiles();
    QVariantMap arguments() const;
    void run();
    void showResult(const PythonBridge::Result &result);
    void save();
    void savePdf(const QString &path);

    EEGData *m_data;
    PythonBridge::Result m_result;
    QStringList m_files;

    QComboBox *m_analysis, *m_event, *m_channel, *m_band, *m_method;
    QDoubleSpinBox *m_from, *m_to;
    QPushButton *m_filesButton, *m_runButton, *m_saveButton;
    QWidget *m_eventBox, *m_bandBox, *m_methodBox;
    QLabel *m_explain, *m_picture, *m_text;
};
