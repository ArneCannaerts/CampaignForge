#include "ui/listtab.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <stdexcept>

#include "ui/uihelpers.h"

ListTab::ListTab(const QString& hint, std::function<QStringList()> getRows, std::function<bool()> add,
                 std::function<void(int)> remove, std::function<void(int)> details, QWidget* parent)
    : QWidget(parent), getRows(getRows), add(add), remove(remove), details(details)
{
    QLabel* hintLabel = new QLabel(hint);
    hintLabel->setWordWrap(true);
    list = new QListWidget;
    list->setWordWrap(true);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    addButton = new QPushButton("Add");
    QPushButton* removeButton = new QPushButton("Remove");
    connect(addButton, &QPushButton::clicked, this, &ListTab::OnAdd);
    addButton->setVisible(static_cast<bool>(add));   // without a function there is another way to add
    connect(list, &QListWidget::currentRowChanged, this, &ListTab::Selected);
    connect(removeButton, &QPushButton::clicked, this, &ListTab::OnRemove);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    if (details)
    {
        QPushButton* detailsButton = new QPushButton("Details");
        connect(detailsButton, &QPushButton::clicked, this, &ListTab::OnDetails);
        connect(list, &QListWidget::itemDoubleClicked, this, &ListTab::OnDetails);
        buttons->addWidget(detailsButton);
    }
    buttons->addWidget(removeButton);
    buttons->addStretch();

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(hintLabel);
    middle = new QHBoxLayout;
    middle->addWidget(list, 1);
    layout->addLayout(middle, 1);
    layout->addLayout(buttons);
}

void ListTab::Refresh()
{
    const int row = list->currentRow();
    list->clear();
    list->addItems(getRows());
    list->setCurrentRow(row);   // nothing happens if that row is gone

    const bool missing = isMissing && isMissing();
    if (needs != nullptr)
        needs->setVisible(missing);
    addButton->setEnabled(!missing);
}

void ListTab::Select(int row)
{
    list->setCurrentRow(row);
}

void ListTab::AddBeside(QWidget* widget)
{
    middle->addWidget(widget, 3);
}

void ListTab::SetNeeds(std::function<bool()> missing, const QString& text, const QString& buttonText,
                       std::function<void()> goThere)
{
    isMissing = missing;

    QPushButton* button = new QPushButton(buttonText);
    connect(button, &QPushButton::clicked, this, goThere);

    needs = new QWidget;
    QHBoxLayout* row = new QHBoxLayout(needs);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(new QLabel(text));
    row->addWidget(button);
    row->addStretch();
    static_cast<QVBoxLayout*>(layout())->insertWidget(1, needs);   // under the explanation
}

void ListTab::OnAdd()
{
    if (!add())
        return;   // cancelled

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
    emit Changed();
}

void ListTab::OnDetails()
{
    const int row = list->currentRow();
    if (row < 0)
        return;   // nothing selected

    details(row);
    emit Changed();
}
