#include "ui/MainWindow.h"

#include <QApplication>

/** @brief Qt application entry point for the operator console. */
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    oasc::host::MainWindow window;
    window.show();
    return app.exec();
}
