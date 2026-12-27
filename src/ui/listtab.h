#ifndef LISTTAB_H
#define LISTTAB_H

#include <QStringList>
#include <QWidget>
#include <functional>

class QHBoxLayout;
class QListWidget;
class QPushButton;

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
    void AddBeside(QWidget* widget);   // puts something next to the list, such as the map

    // Nothing can be added while isMissing() is true. The tab then shows this text and a button that
    // calls goThere.
    void SetNeeds(std::function<bool()> isMissing, const QString& text, const QString& buttonText,
                  std::function<void()> goThere);

signals:
    void Selected(int row);   // -1 = nothing
    void Changed();   // the campaign changed, so every tab has to refresh

private:
    void OnAdd();
    void OnRemove();
    void OnDetails();

    std::function<QStringList()> getRows;
    std::function<bool()> add;
    std::function<void(int)> remove;
    std::function<void(int)> details;
    std::function<bool()> isMissing;
    QListWidget* list = nullptr;
    QHBoxLayout* middle = nullptr;   // the list and what is beside it
    QWidget* needs = nullptr;   // the text and button of SetNeeds
    QPushButton* addButton = nullptr;
};

#endif // LISTTAB_H
