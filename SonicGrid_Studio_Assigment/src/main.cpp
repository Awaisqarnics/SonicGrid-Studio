#include "MainWindow.h"
#include "GridWidget.h"
#include "SelfTest.h"
#include <QApplication>
#include <QPixmap>
#include <QTimer>
#include <cstring>
#include <iostream>

int main(int argc, char* argv[]) {
    // "SonicGrid --selftest" runs the built-in checks in the console and exits.
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--selftest") == 0) return SelfTest::runAll(std::cout) == 0 ? 0 : 1;
    }

    QApplication app(argc, argv);
    app.setApplicationName("SonicGrid Studio");
    MainWindow window;
    window.show();

    // Developer aid: "SonicGrid --screenshot file.png" saves the window and exits.
    for (int i = 1; i + 1 < argc; i++) {
        if (std::strcmp(argv[i], "--screenshot") == 0) {
            const QString path = argv[i + 1];
            QTimer::singleShot(400, [&window, path, &app] {
                window.grab().save(path);
                app.quit();
            });
        }
    }
    return app.exec();
}
