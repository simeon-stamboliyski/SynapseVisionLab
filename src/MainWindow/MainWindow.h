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

class LslStream;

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
    void updateFrequencyChannels();
    void openFile(const QString &filePath);

    bool hasData();
    void addFileActions(QMenu *menu);
    void rememberFile(const QString &filePath);
    bool completeFileName(QString &filePath, const QString &filter);
    void exportBids();
    void addViewActions(QMenu *menu);
    void listGroups(QMenu *menu);
    void showGroup(const QString &name);
    void addToolActions(QMenu *menu);
    void processFolder();
    void createProcessingMenu();
    void runSteps(const QString &text);
    void createAnalysisMenu();
    void createLiveMenu();
    void onLiveData();
    void onLiveToggle();
    bool startLive();
    void setLive(bool on);
    void createHelpMenu();
    void addToolTips();
    QDockWidget *addPanel(const QString &title, QWidget *content);
    void createPanels();
    void setupLayout();
    void saveLayout();
    void listLayouts(QMenu *menu);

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
    
    // Display controls
    QDoubleSpinBox *m_timeStartSpin;
    QDoubleSpinBox *m_timeDurationSpin;
    QDoubleSpinBox *m_verticalScaleSpin;
    QDoubleSpinBox *m_offsetScaleSpin;
    
    // Menu actions
    QAction *m_actOpen;
    QAction *m_actSave;
    QAction *m_actSaveAs;
    QAction *m_actExit;
    
    QAction *m_actShowGrid;
    QAction *m_actShowChannels;
    QAction *m_actShowProcessing; 
    QAction *m_actZoomIn;
    QAction *m_actZoomOut;
    QAction *m_actPanLeft;
    QAction *m_actPanRight;
    
    QAction *m_actStatistics;
    QAction *m_actGuided;
    QAction *m_actLive;
    LslStream *m_live;
    QList<QAction*> m_offWhileLive;
    
    // Status bar
    QLabel *m_statusFile;
    QLabel *m_statusChannels;
    QLabel *m_statusDuration;
    QLabel *m_statusSamplingRate;
    QProgressBar *m_progressBar;
    
    QString m_currentFilePath;
};

#endif // MAINWINDOW_H