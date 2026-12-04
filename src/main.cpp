#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QSurfaceFormat>
#include <QTimer>
#include <iostream>

int main(int argc, char *argv[]) {
    // [From Project 5 / CS1230 lab stencil] QSurfaceFormat setup, QApplication, MainWindow.
    // The --render-tests option below is our own.
    // Must be set BEFORE QApplication is created.
    // OpenGL 4.1 core = the highest version macOS supports.
    QSurfaceFormat fmt;
    fmt.setVersion(4, 1);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    fmt.setSamples(0);   // MSAA is irrelevant: we render into our own FBOs
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication a(argc, argv);

    QCoreApplication::setApplicationName("Star Birbs at Brown");
    QCoreApplication::setOrganizationName("CS 1230");
    QCoreApplication::setApplicationVersion(QT_VERSION_STR);

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption testsOption("render-tests",
        "Render every test case (src/tests/testcases.cpp) into <dir> as PNGs, then quit.", "dir");
    parser.addOption(testsOption);
    parser.process(a);

    MainWindow w;
    w.resize(1400, 850);
    w.show();

    int return_val = 0;
    if (parser.isSet(testsOption)) {
        const QString dir = parser.value(testsOption);
        int failures = 0;
        // Wait until the window is on screen so initializeGL has run.
        QTimer::singleShot(300, &w, [&]() {
            failures = w.realtime()->renderTestCases(dir);
            a.quit();
        });
        a.exec();
        return_val = failures == 0 ? 0 : 1;
    } else {
        return_val = a.exec();
    }

    w.finish();
    return return_val;
}
