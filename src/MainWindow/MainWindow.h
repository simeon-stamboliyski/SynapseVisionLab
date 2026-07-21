#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QAction>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QListWidget>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QProgressBar>
#include "../DataModels/EEGData.h"
#include "../Visualization/EEGChartView.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
private slots:
    void onFileOpen();
    void onFileSave();
    void onFileSaveAs();
    void onFileExit();
    
    void onVisibleChannelsChanged(const QVector<int> &channels);
    
    void onFilterApply();
    void onGainApply();
    void onOffsetApply();
    void onNormalizeApply();
    void onDCRemoveApply();
    void onNotchFilterApply();
    void onMontageApply();
    void onResetMontage();

    void onTimeRangeChanged(double start, double duration);
    void onVerticalScaleChanged(double value);
    void onOffsetScaleChanged(double value);
    
    void onShowStatistics();
    
    void updateStatusBar();
    void updateChannelList();

    void showPowerSpectrum(int channelIndex, int windowSizeIndex);
    void showBandPower(int channelIndex);
    void showSpectrogram(int channelIndex);

signals:
    void channelCountChanged(int newCount);
    
private:
    void createActions();
    void createMenus();
    void createToolBars();
    void createDockWidgets();
    void createCentralWidget();
    void createStatusBar();
    void updateWorkspaceHeader();
    void refreshFrequencyAnalysisControls();
    void updateChannelSummary();

    void onChannelItemChanged(QListWidgetItem *item);
    
private:
    // Core data and view
    EEGData *m_eegData;
    EEGChartView *m_chartView;
    
    // UI components
    QDockWidget *m_channelDock;
    QListWidget *m_channelList;
    
    QDockWidget *m_processingDock;
    QWidget *m_processingWidget;

    QToolBar *m_panelToolBar;
    
    // Processing controls
    QComboBox *m_filterTypeCombo;
    QDoubleSpinBox *m_lowCutSpin;
    QDoubleSpinBox *m_highCutSpin;
    QDoubleSpinBox *m_gainSpin;
    QDoubleSpinBox *m_offsetSpin;
    QComboBox *m_notchFreqCombo;
    QComboBox *m_montageCombo;
    QSpinBox *m_channelSelectSpin;
    QComboBox *m_frequencyChannelCombo;
    QComboBox *m_frequencyWindowCombo;
    QLabel *m_frequencyRangeLabel;

    // Display controls
    QDoubleSpinBox *m_timeStartSpin;
    QDoubleSpinBox *m_timeDurationSpin;
    QDoubleSpinBox *m_verticalScaleSpin;
    QDoubleSpinBox *m_offsetScaleSpin;

    // Workspace header
    QLabel *m_workspaceTitleLabel;
    QLabel *m_workspaceSubtitleLabel;
    QLabel *m_workspaceChannelsBadge;
    QLabel *m_workspaceDurationBadge;
    QLabel *m_workspaceRateBadge;
    QLabel *m_channelSummaryLabel;
    
    // Menu actions
    QAction *m_actOpen;
    QAction *m_actSave;
    QAction *m_actSaveAs;
    QAction *m_actExit;
    
    QAction *m_actShowChannels;
    QAction *m_actShowProcessing; 
    QAction *m_actZoomIn;
    QAction *m_actZoomOut;
    QAction *m_actPanLeft;
    QAction *m_actPanRight;
    
    QAction *m_actStatistics;
    QAction *m_actAbout;
    
    // Status bar
    QLabel *m_statusFile;
    QLabel *m_statusChannels;
    QLabel *m_statusDuration;
    QLabel *m_statusSamplingRate;
    QProgressBar *m_progressBar;
    
    QString m_currentFilePath;
};

#endif // MAINWINDOW_H
