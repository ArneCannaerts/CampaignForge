#ifndef PANEL_H
#define PANEL_H

#include <QDialog>
#include <QPixmap>
#include <QPointer>

namespace cforge
{

// A dialog that lies inside the main window, like a page on the table, instead of being a window of its
// own. What is behind it gets darker and can't be clicked. Use it just like a QDialog: fill it, then exec().
// Vereiste 51: useful Qt class (self made)
// Panel is een eigen subklasse van QDialog die een dialoog als pagina binnen het hoofdvenster
// toont, met een verduisterde achtergrond. Alle pop-ups van het spel gebruiken ze, zodat er nooit
// losse vensters openen.
class Panel : public QDialog
{
    Q_OBJECT

public:
    Panel(const QString& title, QWidget* parent);
    ~Panel() override;

    static bool IsAnyOpen();

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void Fit();   // big enough for what is in it, in the middle of the window

    QPointer<QWidget> shade;        // over everything behind the panel
    QPointer<QWidget> focusBefore;  // gets the keyboard back
    bool hasOwnSize = false;
    static int open;
};

// Tells something that the players have to click away
void ShowMessage(QWidget* parent, const QString& title, const QString& text, const QPixmap& picture = QPixmap());

} // namespace cforge

#endif // PANEL_H
