#pragma once
#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

inline void setDarkColors(QPalette &colors) {
    const QColor panel(45, 48, 55), text(225, 228, 232), faded(120, 124, 130);
    colors.setColor(QPalette::Window, QColor(32, 34, 39));
    colors.setColor(QPalette::Base, QColor(24, 26, 30));
    colors.setColor(QPalette::AlternateBase, QColor(38, 41, 47));
    colors.setColor(QPalette::Button, panel);
    colors.setColor(QPalette::ToolTipBase, panel);
    colors.setColor(QPalette::ToolTipText, text);
    colors.setColor(QPalette::PlaceholderText, QColor(140, 144, 150));
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        colors.setColor(role, text);
        colors.setColor(QPalette::Disabled, role, faded);
    }
}

inline void applyTheme(bool dark) {
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QPalette colors = QApplication::style()->standardPalette();
    if (dark) setDarkColors(colors);
    colors.setColor(QPalette::Highlight, QColor(52, 120, 200));
    colors.setColor(QPalette::HighlightedText, Qt::white);
    colors.setColor(QPalette::Link, QColor(80, 150, 230));
    QApplication::setPalette(colors);

    QString style = "QPushButton { padding: 5px 12px; }"
                    "QGroupBox { font-weight: bold; }";
    if (dark) {
        style += "QListView::indicator { width: 12px; height: 12px; border: 1px solid #888; }"
                 "QListView::indicator:checked { background: #3478c8; }";
    }
    qApp->setStyleSheet(style);
}
