#include "ShortcutsDialog.h"
#include <QAction>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QScrollArea>
#include <QSettings>
#include <QVBoxLayout>

static QString plainName(const QAction *action) {
    return action->text().remove('&').remove("...");
}

static QString settingName(const QAction *action) {
    return "shortcuts/" + (action->objectName().isEmpty() ? plainName(action) : action->objectName());
}

static QVector<QAction*> commands(const QMenu *menu) {
    QVector<QAction*> list;
    for (QAction *action : menu->actions()) {
        if (!action->isSeparator() && !action->menu()) list << action;
    }
    return list;
}

void ShortcutsDialog::restore(QMenuBar *menus) {
    QSettings settings;
    for (QAction *title : menus->actions()) {
        for (QAction *action : commands(title->menu())) {
            QVariant keys = settings.value(settingName(action));
            if (keys.isValid()) action->setShortcut(QKeySequence(keys.toString()));
        }
    }
}

ShortcutsDialog::ShortcutsDialog(QMenuBar *menus, QWidget *parent) : QDialog(parent) {
    setWindowTitle("Keyboard shortcuts");
    resize(520, 640);

    QWidget *page = new QWidget;
    QFormLayout *rows = new QFormLayout(page);
    for (QAction *title : menus->actions()) {
        rows->addRow(new QLabel("<b>" + plainName(title) + "</b>"));
        for (QAction *action : commands(title->menu())) {
            QKeySequenceEdit *keys = new QKeySequenceEdit(action->shortcut());
            keys->setToolTip("Click here and press the new keys");
            m_keys[action] = keys;
            rows->addRow(plainName(action), keys);
        }
    }
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidget(page);
    scroll->setWidgetResizable(true);

    QLabel *mouse = new QLabel("On the chart: scroll to zoom in time, Ctrl + scroll for taller waves, "
                               "Shift + scroll to spread the channels, Shift + drag to move, "
                               "Alt + drag to mark a bad segment, G to show or hide the grid.");
    mouse->setWordWrap(true);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &ShortcutsDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Click a field and press the new keys."));
    layout->addWidget(scroll);
    layout->addWidget(mouse);
    layout->addWidget(buttons);
}

void ShortcutsDialog::save() {
    QMap<QString, QAction*> used;
    for (QAction *action : m_keys.keys()) {
        QString keys = m_keys[action]->keySequence().toString();
        if (keys.isEmpty()) continue;
        if (used.contains(keys)) {
            QString both = plainName(used[keys]) + " and " + plainName(action);
            QMessageBox::warning(this, "Keyboard shortcuts", keys + " is used by both " + both + ".");
            return;
        }
        used[keys] = action;
    }
    QSettings settings;
    for (QAction *action : m_keys.keys()) {
        QKeySequence keys = m_keys[action]->keySequence();
        if (keys == action->shortcut()) continue;
        action->setShortcut(keys);
        settings.setValue(settingName(action), keys.toString());
    }
    accept();
}
