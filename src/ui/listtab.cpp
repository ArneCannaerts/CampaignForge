#include "ui/listtab.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <stdexcept>

#include "ui/uihelpers.h"

ListTab::ListTab(std::function<QStringList()> getRows, std::function<bool()> add, std::function<void(int)> remove, QWidget* parent)
    : QWidget(parent), getRows(getRows), add(add), remove(remove)
{
    list = new QListWidget;
    list->setWordWrap(true);

    QPushButton* addButton = new QPushButton("Add");
    QPushButton* removeButton = new QPushButton("Remove");
    connect(addButton, &QPushButton::clicked, this, &ListTab::OnAdd);
    connect(removeButton, &QPushButton::clicked, this, &ListTab::OnRemove);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addWidget(removeButton);
    buttons->addStretch();

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(list);
    layout->addLayout(buttons);
}

void ListTab::Refresh()
{
    list->clear();
    list->addItems(getRows());
}

void ListTab::OnAdd()
{
    if (!add())
        return;   // cancelled

    Refresh();
    emit Changed();
}

void ListTab::OnRemove()
{
    const int row = list->currentRow();
    if (row < 0)
        return;   // nothing selected

    try
    {
        remove(row);
    }
    catch (const std::logic_error& error)   // something else still uses it
    {
        ShowError(this, ToQt(error.what()));
        return;
    }
    Refresh();
    emit Changed();
}
