#ifndef LISTTAB_H
#define LISTTAB_H

#include <QIcon>
#include <QStringList>
#include <QWidget>
#include <functional>

#include "ui/cards.h"

class QHBoxLayout;
class QLabel;
class QListWidget;
class QPushButton;
class QTextBrowser;

namespace cforge
{

// One tab of the campaign builder: a short explanation and a list with buttons.
// The builder tells it what to show and what the buttons do.
class ListTab : public QWidget
{
    Q_OBJECT

public:
    ListTab(const QString& hint,                     // what this tab is for
            std::function<QStringList()> getRows,    // the text of every row
            std::function<bool()> add,               // opens the form, true if something was added, may be empty
            std::function<void(int)> remove,         // removes row number n, may throw std::logic_error
            std::function<void(int)> details,        // opens the details of row number n, may be empty
            QWidget* parent = nullptr);

    void Refresh();
    void Select(int row);
    int GetSelected() const;            // -1 = nothing
    void SetIcons(std::function<QIcon(int)> getIcon);   // the icon of row number n
    void AddButton(QPushButton* button);                // next to Add and Remove
    void SetCards(std::function<Card(int)> getCard);    // shows a page about the selected row next to the list
    void AddBeside(QWidget* widget);   // puts something next to the list, such as the map

    // Nothing can be added while isMissing() is true. The tab then shows this text and a button that
    // calls goThere.
    void SetNeeds(std::function<bool()> isMissing, const QString& text, const QString& buttonText,
                  std::function<void()> goThere);

signals:
    void Selected(int row);   // -1 = nothing
    void Changed();   // the campaign changed, so every tab has to refresh

private:
    void ShowCard();
    void OnAdd();
    void OnRemove();
    void OnDetails();

    std::function<QStringList()> getRows;
    std::function<QIcon(int)> getIcon;
    std::function<Card(int)> getCard;
    std::function<bool()> add;
    std::function<void(int)> remove;
    std::function<void(int)> details;
    std::function<bool()> isMissing;
    QListWidget* list = nullptr;
    QHBoxLayout* middle = nullptr;   // the list and what is beside it
    QHBoxLayout* buttons = nullptr;
    QWidget* needs = nullptr;   // the text and button of SetNeeds
    QPushButton* addButton = nullptr;
    QLabel* picture = nullptr;       // both of the card
    QTextBrowser* page = nullptr;
};

} // namespace cforge

#endif // LISTTAB_H
