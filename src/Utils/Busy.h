#pragma once
#include <QEventLoop>
#include <QProgressDialog>
#include <QThread>
#include <exception>
#include <functional>
#include <memory>

inline void runBusy(QWidget *parent, const QString &text, const std::function<void()> &work) {
    QProgressDialog box(text, QString(), 0, 0);
    box.setWindowTitle("Please wait");
    box.show();
    parent->setEnabled(false);

    std::exception_ptr error;
    std::unique_ptr<QThread> thread(QThread::create([&] {
        try {
            work();
        } catch (...) {
            error = std::current_exception();
        }
    }));
    thread->setStackSize(16 * 1024 * 1024);
    QEventLoop loop;
    QObject::connect(thread.get(), &QThread::finished, &loop, &QEventLoop::quit);
    thread->start();
    loop.exec();
    thread->wait();

    parent->setEnabled(true);
    if (error) std::rethrow_exception(error);
}
