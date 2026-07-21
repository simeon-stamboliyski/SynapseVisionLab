#include "MainWindow.h"
#include "UI/WorkbenchTheme.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("SynapseVisionLab");
    app.setOrganizationName("SynapseVisionLab");
    WorkbenchTheme::applyApplicationTheme(app);

    MainWindow window;
    window.show();
    
    return app.exec();
}
