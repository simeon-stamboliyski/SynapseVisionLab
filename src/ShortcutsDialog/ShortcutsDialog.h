#pragma once
#include <QDialog>
#include <QMap>

class QAction;
class QKeySequenceEdit;
class QMenuBar;

class ShortcutsDialog : public QDialog {
public:
    ShortcutsDialog(QMenuBar *menus, QWidget *parent = nullptr);

    static void restore(QMenuBar *menus);

private:
    void save();

    QMap<QAction*, QKeySequenceEdit*> m_keys;
};
