#include "../mainwindow.h"

#include <QApplication>

#include "ui/theme.h"

// Vereiste 36: everything in one or more self-made useful namespace(s)
// Alle klassen en functies van het spel staan in namespace cforge, zodat namen zoals Map, Item of
// Player nooit botsen met namen uit Qt of een andere library. Enkel main() staat erbuiten.
// Vereiste 11: clean main (i.e. nothing in the main that should be in a class)
// main() maakt enkel de QApplication, zet het thema en toont het MainWindow. Alle opbouw van
// schermen en alle spelregels zitten in klassen.
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    cforge::ApplyTheme(a);
    cforge::MainWindow w;
    w.show();
    return QApplication::exec();
}
