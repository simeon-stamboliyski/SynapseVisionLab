#include "MainWindow.h"
#include "Core/Batch.h"
#include <QApplication>
#include <QCommandLineParser>
#include <cstdio>

static int runCli(const QCoreApplication &app) {
    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addOption({"batch", "Folder of EEG files to process.", "folder"});
    cli.addOption({"steps", "Steps, e.g. bandpass:1:40,notch:50,avgref. The README lists all of them.", "list"});
    cli.addOption({"out", "Output folder (default <folder>/processed).", "folder"});
    cli.process(app);

    StepList steps = parseSteps(cli.value("steps"));
    if (steps.empty()) {
        fprintf(stderr, "Unknown or missing --steps\n");
        return 2;
    }
    QString in = cli.value("batch");
    QString out = cli.isSet("out") ? cli.value("out") : in + "/processed";
    int failed = 0;
    for (const BatchResult &result : runBatch(in, out, steps)) {
        const char *word = result.ok ? "OK  " : "FAIL";
        printf("%s %s %s\n", word, qPrintable(result.file), qPrintable(result.error));
        if (!result.ok) ++failed;
    }
    printf("Saved to %s\n", qPrintable(out));
    return failed ? 1 : 0;
}

int main(int argc, char *argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (QString(argv[i]) != "--batch") continue;
        QCoreApplication app(argc, argv);
        return runCli(app);
    }

    QApplication app(argc, argv);
    app.setApplicationName("SynapseVisionLab");
    app.setOrganizationName("SynapseVisionLab");

    MainWindow window;
    window.show();
    
    return app.exec();
}