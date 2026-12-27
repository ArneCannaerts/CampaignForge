#include "../mainwindow.h"

#include <QApplication>

#include "ui/theme.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    ApplyTheme(a);
    MainWindow w;
    w.show();
    return QApplication::exec();
}
