#pragma once

#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QDockWidget>
#include <QFont>
#include <QFrame>
#include <QHeaderView>
#include <QListWidget>
#include <QPalette>
#include <QSplitter>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTableWidget>
#include <QToolBar>
#include <QValueAxis>
#include "../Visualization/qcustomplot.h"

QT_CHARTS_USE_NAMESPACE

namespace WorkbenchTheme {

inline QColor backgroundColor() { return QColor("#0b1117"); }
inline QColor surfaceColor() { return QColor("#101822"); }
inline QColor surfaceAltColor() { return QColor("#141f2a"); }
inline QColor panelColor() { return QColor("#172330"); }
inline QColor borderColor() { return QColor("#243240"); }
inline QColor textColor() { return QColor("#e7edf5"); }
inline QColor mutedTextColor() { return QColor("#8d9caf"); }
inline QColor accentColor() { return QColor("#49b2d7"); }
inline QColor accentStrongColor() { return QColor("#7fd2f0"); }
inline QColor warningColor() { return QColor("#e4b15e"); }
inline QColor lightSurfaceColor() { return QColor("#ffffff"); }
inline QColor lightBorderColor() { return QColor("#cdd6df"); }
inline QColor lightTextColor() { return QColor("#1d2733"); }
inline QColor lightMutedTextColor() { return QColor("#566574"); }

inline QString metricBadgeText(const QString &label, const QString &value) {
    return QString("%1  %2").arg(label, value);
}

inline QString applicationStyleSheet() {
    return QStringLiteral(R"(
QMainWindow, QDialog, QWidget {
    background-color: #0b1117;
    color: #e7edf5;
    font-size: 10pt;
}

QLabel {
    background: transparent;
}

QToolTip {
    color: #e7edf5;
    background-color: #101822;
    border: 1px solid #243240;
    padding: 6px 8px;
}

QMenuBar {
    background: #101822;
    border-bottom: 1px solid #22303b;
    padding: 4px 10px;
}

QMenuBar::item {
    background: transparent;
    border-radius: 7px;
    padding: 6px 10px;
    margin: 2px;
}

QMenuBar::item:selected {
    background: #172330;
}

QMenu {
    background: #101822;
    border: 1px solid #243240;
    padding: 8px;
}

QMenu::item {
    border-radius: 7px;
    padding: 8px 28px 8px 12px;
}

QMenu::item:selected {
    background: #183247;
}

QToolBar#workspaceToolBar {
    background: #101822;
    border: none;
    border-bottom: 1px solid #22303b;
    padding: 8px 14px;
    spacing: 6px;
}

QToolButton {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 2px;
    color: #dde6f0;
    margin: 2px;
    padding: 8px 12px;
}

QToolButton:hover {
    background: #172330;
    border-color: #243240;
}

QToolButton:pressed {
    background: #0f1a24;
}

QToolButton:checked {
    background: #183247;
    border-color: #2f5c78;
    color: #f4f8fb;
}

QDockWidget {
    font-weight: 600;
}

QDockWidget::title {
    background: #101822;
    border-bottom: 1px solid #22303b;
    padding: 10px 12px;
    text-align: left;
}

QFrame#workspaceHeader {
    background: #101822;
    border: 1px solid #22303b;
    border-radius: 3px;
}

QFrame#signalViewerCard {
    background: #ffffff;
    border: 1px solid #cdd6df;
    border-radius: 3px;
}

QLabel#workspaceTitle {
    color: #f4f8fb;
    font-size: 18pt;
    font-weight: 600;
}

QLabel#workspaceSubtitle {
    color: #8d9caf;
    font-size: 10pt;
}

QLabel#cardTitle {
    color: #f4f8fb;
    font-size: 12pt;
    font-weight: 600;
}

QLabel#viewerHint, QLabel#panelSubtitle, QLabel#analysisSubtitle {
    color: #8d9caf;
    font-size: 9pt;
}

QFrame#signalViewerCard QLabel#cardTitle {
    color: #1d2733;
}

QFrame#signalViewerCard QLabel#viewerHint {
    color: #566574;
}

QLabel#metricBadge {
    background: #172330;
    border: 1px solid #294153;
    border-radius: 999px;
    color: #dde6f0;
    font-weight: 600;
    padding: 8px 12px;
}

QScrollArea {
    border: none;
    background: transparent;
}

QGroupBox {
    background: #101822;
    border: 1px solid #22303b;
    border-radius: 2px;
    font-weight: 600;
    margin-top: 0px;
    padding: 24px 10px 10px 10px;
}

QGroupBox::title {
    background: transparent;
    color: #f4f8fb;
    left: 0px;
    padding: 8px 0 4px 10px;
    subcontrol-origin: padding;
    subcontrol-position: top left;
}

QLineEdit, QPlainTextEdit, QComboBox, QSpinBox, QDoubleSpinBox, QAbstractSpinBox {
    background: #0f1620;
    border: 1px solid #263746;
    border-radius: 1px;
    min-height: 18px;
    padding: 6px 10px;
    selection-background-color: #21506d;
}

QComboBox::drop-down {
    border: none;
    width: 24px;
}

QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
    background: #192430;
    border: none;
    width: 18px;
}

QSpinBox#channelSpinBox {
    padding-right: 24px;
}

QSpinBox#channelSpinBox::up-button, QSpinBox#channelSpinBox::down-button {
    background: #16232f;
    border-left: 1px solid #263746;
    width: 22px;
}

QSpinBox#channelSpinBox::up-button {
    border-top-right-radius: 1px;
}

QSpinBox#channelSpinBox::down-button {
    border-top: 1px solid #263746;
    border-bottom-right-radius: 1px;
}

QPushButton {
    background: #173043;
    border: 1px solid #244b65;
    border-radius: 1px;
    color: #f4f8fb;
    font-weight: 600;
    min-height: 18px;
    padding: 8px 14px;
}

QPushButton:hover {
    background: #20415a;
}

QPushButton:pressed {
    background: #13293a;
}

QPushButton[variant="secondary"] {
    background: #141f2a;
    border-color: #243240;
    color: #dde6f0;
}

QPushButton[variant="secondary"]:hover {
    background: #1a2733;
}

QPushButton[variant="danger"] {
    background: #4b252b;
    border-color: #804149;
}

QPushButton[variant="danger"]:hover {
    background: #5c2d35;
}

QListWidget {
    background: #101822;
    border: 1px solid #22303b;
    border-radius: 2px;
    outline: none;
    padding: 6px;
}

QListWidget::item {
    border: 1px solid transparent;
    border-radius: 1px;
    margin: 2px 0;
    padding: 5px 10px;
}

QListWidget::item:hover {
    background: #172330;
    border-color: #243240;
}

QListWidget::item:selected {
    background: #172330;
    border-color: #294153;
}

QCheckBox {
    spacing: 8px;
}

QCheckBox::indicator {
    width: 18px;
    height: 18px;
    background: #0f1620;
    border: 1px solid #304251;
    border-radius: 6px;
}

QCheckBox::indicator:checked {
    background: #49b2d7;
    border-color: #7fd2f0;
}

QTableWidget {
    background: #101822;
    alternate-background-color: #0d141c;
    border: 1px solid #22303b;
    border-radius: 2px;
    gridline-color: #22303b;
    padding: 6px;
}

QHeaderView::section {
    background: #131d27;
    border: none;
    border-bottom: 1px solid #22303b;
    padding: 8px 10px;
    font-weight: 600;
}

QStatusBar {
    background: #101822;
    border-top: 1px solid #22303b;
}

QStatusBar::item {
    border: none;
    padding: 0 10px;
}

QProgressBar {
    background: #0d141c;
    border: 1px solid #22303b;
    border-radius: 999px;
    color: #dbe4ee;
    min-height: 12px;
    text-align: center;
}

QProgressBar::chunk {
    background: #49b2d7;
    border-radius: 999px;
}

QScrollBar:vertical {
    background: #0d141c;
    margin: 12px 2px 12px 0;
    width: 12px;
}

QScrollBar::handle:vertical {
    background: #2a3a48;
    border-radius: 6px;
    min-height: 24px;
}

QScrollBar::handle:vertical:hover {
    background: #355062;
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical,
QScrollBar:horizontal, QScrollBar::add-line:horizontal,
QScrollBar::sub-line:horizontal, QScrollBar::add-page:horizontal,
QScrollBar::sub-page:horizontal {
    background: transparent;
    border: none;
}

QSplitter::handle {
    background: #0d141c;
}
)");
}

inline void applyApplicationTheme(QApplication &app) {
    if (QStyle *fusionStyle = QStyleFactory::create("Fusion")) {
        app.setStyle(fusionStyle);
    }

    QFont font = app.font();
#ifdef Q_OS_WIN
    font.setFamily("Segoe UI");
#endif
    font.setPointSize(10);
    app.setFont(font);

    QPalette palette;
    palette.setColor(QPalette::Window, backgroundColor());
    palette.setColor(QPalette::WindowText, textColor());
    palette.setColor(QPalette::Base, QColor("#0f1620"));
    palette.setColor(QPalette::AlternateBase, QColor("#101822"));
    palette.setColor(QPalette::ToolTipBase, surfaceColor());
    palette.setColor(QPalette::ToolTipText, textColor());
    palette.setColor(QPalette::Text, textColor());
    palette.setColor(QPalette::Button, surfaceColor());
    palette.setColor(QPalette::ButtonText, textColor());
    palette.setColor(QPalette::BrightText, Qt::white);
    palette.setColor(QPalette::Highlight, accentColor());
    palette.setColor(QPalette::HighlightedText, QColor("#0b1117"));
    app.setPalette(palette);

    app.setStyleSheet(applicationStyleSheet());
}

inline void polishToolBar(QToolBar *toolBar) {
    if (!toolBar) {
        return;
    }

    toolBar->setObjectName("workspaceToolBar");
    toolBar->setIconSize(QSize(18, 18));
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
}

inline void polishDock(QDockWidget *dock, int minimumWidth) {
    if (!dock) {
        return;
    }

    dock->setMinimumWidth(minimumWidth);
}

inline void polishStatusBar(QStatusBar *statusBar) {
    if (!statusBar) {
        return;
    }

    statusBar->setSizeGripEnabled(false);
}

inline void polishList(QListWidget *list) {
    if (!list) {
        return;
    }

    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setSpacing(2);
    list->setWordWrap(true);
    list->setUniformItemSizes(false);
}

inline void polishTable(QTableWidget *table) {
    if (!table) {
        return;
    }

    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setShowGrid(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

inline void polishChartView(QChartView *chartView) {
    if (!chartView) {
        return;
    }

    chartView->setFrameShape(QFrame::NoFrame);
    chartView->setBackgroundBrush(Qt::NoBrush);
    chartView->setStyleSheet(QStringLiteral("background: transparent;"));
}

inline void polishChart(QChart *chart) {
    if (!chart) {
        return;
    }

    chart->setBackgroundVisible(true);
    chart->setBackgroundBrush(surfaceColor());
    chart->setBackgroundRoundness(0);
    chart->setDropShadowEnabled(false);
    chart->setPlotAreaBackgroundVisible(true);
    chart->setPlotAreaBackgroundBrush(QColor("#0d141c"));
    chart->setTitleBrush(QBrush(textColor()));
    chart->legend()->setBrush(QBrush(QColor("#131d27")));
    chart->legend()->setColor(textColor());
    chart->legend()->setLabelColor(textColor());
    chart->legend()->setBorderColor(borderColor());
    chart->setMargins(QMargins(18, 16, 18, 16));
}

inline void polishLightChart(QChart *chart) {
    if (!chart) {
        return;
    }

    chart->setBackgroundVisible(true);
    chart->setBackgroundBrush(lightSurfaceColor());
    chart->setBackgroundRoundness(0);
    chart->setDropShadowEnabled(false);
    chart->setPlotAreaBackgroundVisible(true);
    chart->setPlotAreaBackgroundBrush(lightSurfaceColor());
    chart->setTitleBrush(QBrush(lightTextColor()));
    chart->legend()->setBrush(QBrush(QColor("#f5f7fa")));
    chart->legend()->setColor(lightTextColor());
    chart->legend()->setLabelColor(lightTextColor());
    chart->legend()->setBorderColor(lightBorderColor());
    chart->setMargins(QMargins(18, 16, 18, 16));
}

inline void polishAxis(QValueAxis *axis, bool showGrid) {
    if (!axis) {
        return;
    }

    axis->setLabelsBrush(QBrush(textColor()));
    axis->setTitleBrush(QBrush(mutedTextColor()));
    axis->setLinePen(QPen(borderColor(), 1));
    axis->setGridLinePen(QPen(QColor("#22303b"), 1, Qt::DashLine));
    axis->setMinorGridLinePen(QPen(QColor("#172330"), 1));
    axis->setGridLineVisible(showGrid);
    axis->setMinorGridLineVisible(false);
}

inline void polishLightAxis(QValueAxis *axis, bool showGrid) {
    if (!axis) {
        return;
    }

    axis->setLabelsBrush(QBrush(lightTextColor()));
    axis->setTitleBrush(QBrush(lightMutedTextColor()));
    axis->setLinePen(QPen(lightBorderColor(), 1));
    axis->setGridLinePen(QPen(QColor("#d9e0e7"), 1, Qt::DashLine));
    axis->setMinorGridLinePen(QPen(QColor("#edf1f5"), 1));
    axis->setGridLineVisible(showGrid);
    axis->setMinorGridLineVisible(false);
}

inline void polishSplitter(QSplitter *splitter) {
    if (!splitter) {
        return;
    }

    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(6);
}

inline void polishCustomPlot(QCustomPlot *plot) {
    if (!plot) {
        return;
    }

    plot->setBackground(backgroundColor());
    plot->axisRect()->setBackground(QBrush(QColor("#0d141c")));
    plot->xAxis->setBasePen(QPen(borderColor()));
    plot->yAxis->setBasePen(QPen(borderColor()));
    plot->xAxis->setTickPen(QPen(borderColor()));
    plot->yAxis->setTickPen(QPen(borderColor()));
    plot->xAxis->setSubTickPen(QPen(QColor("#172330")));
    plot->yAxis->setSubTickPen(QPen(QColor("#172330")));
    plot->xAxis->setTickLabelColor(textColor());
    plot->yAxis->setTickLabelColor(textColor());
    plot->xAxis->setLabelColor(mutedTextColor());
    plot->yAxis->setLabelColor(mutedTextColor());
    plot->xAxis->grid()->setPen(QPen(QColor("#22303b"), 1, Qt::DashLine));
    plot->yAxis->grid()->setPen(QPen(QColor("#22303b"), 1, Qt::DashLine));
    plot->xAxis->grid()->setSubGridPen(QPen(QColor("#172330")));
    plot->yAxis->grid()->setSubGridPen(QPen(QColor("#172330")));
    plot->xAxis->grid()->setSubGridVisible(false);
    plot->yAxis->grid()->setSubGridVisible(false);
    plot->xAxis2->setVisible(false);
    plot->yAxis2->setVisible(false);
}

} // namespace WorkbenchTheme
