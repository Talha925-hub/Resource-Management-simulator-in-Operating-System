#include "ui/MainWindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setFont(QFont("Segoe UI", 10));
    MainWindow window;
    window.showMaximized();
    return app.exec();
}
