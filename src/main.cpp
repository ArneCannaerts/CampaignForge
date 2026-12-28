#include "../mainwindow.h"

#include <QApplication>

#include "ui/theme.h"

// Vereiste 36: everything in one or more self-made useful namespace(s)
// Alle klassen en functies van het spel staan in namespace cforge, zodat namen zoals Map, Item of
// Player nooit botsen met namen uit Qt of een andere library. Enkel main() staat erbuiten.
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    cforge::ApplyTheme(a);
    cforge::MainWindow w;
    w.show();
    return QApplication::exec();
}
