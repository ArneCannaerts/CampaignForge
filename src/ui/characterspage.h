#ifndef CHARACTERSPAGE_H
#define CHARACTERSPAGE_H

#include <QWidget>

class QListWidget;

namespace cforge
{

// "My characters" in the menu: make, rename and delete the characters in saves/characters,
// without starting a campaign
class CharactersPage : public QWidget
{
    Q_OBJECT

public:
    explicit CharactersPage(QWidget* parent = nullptr);

    void Refresh();   // reads the folder again, call it every time the page is shown

signals:
    void BackClicked();

private:
    void Create();
    void Rename();
    void Delete();
    QString SelectedFile() const;   // empty (and a message) if nothing is selected

    QListWidget* list = nullptr;
};

} // namespace cforge

#endif // CHARACTERSPAGE_H
