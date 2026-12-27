#ifndef LISTTAB_H
#define LISTTAB_H

#include <QStringList>
#include <QWidget>
#include <functional>

class QListWidget;

// One tab of the campaign builder: a list with an Add and a Remove button.
// The builder tells it what to show and what the buttons do.
class ListTab : public QWidget
{
    Q_OBJECT

public:
    ListTab(std::function<QStringList()> getRows,    // the text of every row
            std::function<bool()> add,               // opens the form, true if something was added
            std::function<void(int)> remove,         // removes row number n, may throw std::logic_error
            QWidget* parent = nullptr);

    void Refresh();

signals:
    void Changed();

private:
    void OnAdd();
    void OnRemove();

    std::function<QStringList()> getRows;
    std::function<bool()> add;
    std::function<void(int)> remove;
    QListWidget* list = nullptr;
};

#endif // LISTTAB_H
