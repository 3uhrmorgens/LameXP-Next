#include <QApplication>
#include <QIcon>
#include <QStyleFactory>
#include "MainWindow.h"
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/LameXPNext.ico")));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    MainWindow window;
    window.show();
    return app.exec();
}
