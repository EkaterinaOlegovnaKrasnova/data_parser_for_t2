#include "mainwindow.h"

#include <QApplication>
#include <QStyleFactory>
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setWindowIcon(QIcon(":/icon.iso"));

   qputenv("QT_QPA_PLATFORM", "windows:darkmode=0");
    MainWindow w;
    w.show();
    return a.exec();
}
