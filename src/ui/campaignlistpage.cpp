#include "ui/campaignlistpage.h"

#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <filesystem>
#include <stdexcept>

#include "campaign/campaign.h"
#include "persistence/cforgestorage.h"

CampaignListPage::CampaignListPage(const QString& title, const QString& folder, const QString& buttonText, QWidget* parent)
    : QWidget(parent), folder(folder), buttonText(buttonText)
{
    setObjectName("inn");   // the theme gives it the inn as background
    setAttribute(Qt::WA_StyledBackground);

    QLabel* titleLabel = new QLabel(title);
    QFont font = titleLabel->font();
    font.setPointSize(20);
    titleLabel->setFont(font);

    // The rows can be longer than the window, so they go inside a scroll area
    rows = new QWidget;
    rowsLayout = new QVBoxLayout(rows);
    rowsLayout->setAlignment(Qt::AlignTop);
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(rows);

    QPushButton* back = new QPushButton("Back to menu");
    connect(back, &QPushButton::clicked, this, &CampaignListPage::BackClicked);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(titleLabel);
    layout->addWidget(scroll);
    layout->addWidget(back, 0, Qt::AlignLeft);
}

void CampaignListPage::Refresh()
{
    // Remove the old rows
    while (QLayoutItem* item = rowsLayout->takeAt(0))
    {
        delete item->widget();
        delete item;
    }

    const QFileInfoList files = QDir(folder).entryInfoList({"*.cforge"}, QDir::Files, QDir::Name);
    for (const QFileInfo& file : files)
        AddRow(file.absoluteFilePath());

    if (files.isEmpty())
        rowsLayout->addWidget(new QLabel("There are no campaigns here yet."));
}

void CampaignListPage::AddRow(const QString& path)
{
    QString name;
    QString description;
    bool canOpen = true;

    try
    {
        const auto campaign = CForgeStorage().Load(std::filesystem::path(path.toStdWString()));
        name = QString::fromStdString(campaign->GetName());
        description = QString::fromStdString(campaign->GetDescription());
    }
    catch (const std::runtime_error& error)
    {
        // A damaged file still gets a row, so you can see that something is wrong with it
        name = QFileInfo(path).fileName();
        description = QString::fromStdString(error.what());
        canOpen = false;
    }

    // PlainText: a name like "<b>" is shown as typed, not read as HTML
    QLabel* nameLabel = new QLabel(name);
    nameLabel->setTextFormat(Qt::PlainText);
    QFont font = nameLabel->font();
    font.setBold(true);
    nameLabel->setFont(font);

    QLabel* descriptionLabel = new QLabel(description);
    descriptionLabel->setTextFormat(Qt::PlainText);
    descriptionLabel->setWordWrap(true);

    QVBoxLayout* texts = new QVBoxLayout;
    texts->addWidget(nameLabel);
    texts->addWidget(descriptionLabel);

    QPushButton* button = new QPushButton(buttonText);
    button->setEnabled(canOpen);
    connect(button, &QPushButton::clicked, this, [this, path]() { emit CampaignChosen(path); });

    QFrame* row = new QFrame;
    row->setObjectName("notice");   // looks like a notice on the wall
    QHBoxLayout* rowLayout = new QHBoxLayout(row);
    rowLayout->addLayout(texts, 1);
    rowLayout->addWidget(button);
    rowsLayout->addWidget(row);
}
