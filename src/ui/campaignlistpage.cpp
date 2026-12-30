#include "ui/campaignlistpage.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <filesystem>
#include <stdexcept>

#include "campaign/campaign.h"
#include "persistence/cforgestorage.h"
#include "persistence/transfer.h"
#include "ui/panel.h"
#include "ui/uihelpers.h"

namespace cforge
{

CampaignListPage::CampaignListPage(const QString& title, const QString& folder, const QString& buttonText,
                                   bool playthroughs, QWidget* parent)
    : QWidget(parent), folder(folder), buttonText(buttonText), playthroughs(playthroughs)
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

    QPushButton* importButton = new QPushButton(playthroughs ? "Import playthrough" : "Import campaign");
    connect(importButton, &QPushButton::clicked, this, &CampaignListPage::Import);
    QHBoxLayout* pageButtons = new QHBoxLayout;
    pageButtons->addWidget(back);
    pageButtons->addStretch();
    pageButtons->addWidget(importButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(titleLabel);
    layout->addWidget(scroll);
    layout->addLayout(pageButtons);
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

    QPushButton* exportButton = new QPushButton("Export");
    exportButton->setEnabled(canOpen);
    connect(exportButton, &QPushButton::clicked, this, [this, path]() { Export(path); });

    QPushButton* deleteButton = new QPushButton("Delete");
    connect(deleteButton, &QPushButton::clicked, this, [this, path, name]() { Delete(path, name); });

    QFrame* row = new QFrame;
    row->setObjectName("notice");   // looks like a notice on the wall
    QHBoxLayout* rowLayout = new QHBoxLayout(row);
    rowLayout->addLayout(texts, 1);
    rowLayout->addWidget(button);
    rowLayout->addWidget(exportButton);
    rowLayout->addWidget(deleteButton);
    rowsLayout->addWidget(row);
}

void CampaignListPage::Delete(const QString& path, const QString& name)
{
    if (!Confirm(this, "Delete \"" + name + "\"? The file goes to the recycle bin."))
        return;
    if (!QFile::moveToTrash(path))
    {
        ShowError(this, "The file could not be deleted: " + path);
        return;
    }
    // Later, because Refresh also deletes the button that was just clicked
    QMetaObject::invokeMethod(this, &CampaignListPage::Refresh, Qt::QueuedConnection);
}

void CampaignListPage::Export(const QString& path)
{
    const QString target = QFileDialog::getSaveFileName(this, "Export", QDir::homePath() + "/" + QFileInfo(path).completeBaseName() + ".zip",
                                                        "Zip (*.zip)");
    if (target.isEmpty())
        return;
    try
    {
        ExportFile(path, target, ProjectFolder() + "/assets");
        ShowMessage(this, "Exported", "Saved to " + target);
    }
    catch (const std::runtime_error& error)
    {
        ShowError(this, ToQt(error.what()));
    }
}

void CampaignListPage::Import()
{
    const QString file = QFileDialog::getOpenFileName(this, "Import", QDir::homePath(), "CampaignForge (*.zip *.cforge)");
    if (file.isEmpty())
        return;
    try
    {
        // Loading it first: a damaged file is not copied
        const QTemporaryDir temp;
        const bool started = !CForgeStorage().Load(ToPath(ReadExport(file, temp.path())))->GetPlayers().empty();
        if (started != playthroughs)
        {
            ShowError(this, started ? "This is a playthrough. Import it under Continue campaign."
                                    : "This campaign was not started yet. Import it under Start new campaign.");
            return;
        }
        ImportFile(file, folder, ProjectFolder() + "/assets", true);
        Refresh();
    }
    catch (const std::runtime_error& error)
    {
        ShowError(this, ToQt(error.what()));
    }
}

} // namespace cforge
