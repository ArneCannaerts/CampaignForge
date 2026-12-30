#include "ui/characterspage.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <stdexcept>

#include "campaign/campaign.h"
#include "mechanics/ruleset/dnd5eruleset.h"
#include "persistence/cforgestorage.h"
#include "persistence/transfer.h"
#include "ui/panel.h"
#include "ui/characterform.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"

namespace cforge
{

CharactersPage::CharactersPage(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("inn");   // the theme gives it the inn as background
    setAttribute(Qt::WA_StyledBackground);

    list = new QListWidget;
    list->setIconSize({64, 64});

    QPushButton* createButton = new QPushButton("Create character");
    QPushButton* renameButton = new QPushButton("Rename");
    QPushButton* deleteButton = new QPushButton("Delete");
    QPushButton* importButton = new QPushButton("Import");
    QPushButton* exportButton = new QPushButton("Export");
    QPushButton* backButton = new QPushButton("Back to menu");
    connect(createButton, &QPushButton::clicked, this, &CharactersPage::Create);
    connect(renameButton, &QPushButton::clicked, this, &CharactersPage::Rename);
    connect(deleteButton, &QPushButton::clicked, this, &CharactersPage::Delete);
    connect(importButton, &QPushButton::clicked, this, &CharactersPage::Import);
    connect(exportButton, &QPushButton::clicked, this, &CharactersPage::Export);
    connect(backButton, &QPushButton::clicked, this, &CharactersPage::BackClicked);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(createButton);
    buttons->addWidget(importButton);
    buttons->addStretch();
    buttons->addWidget(exportButton);
    buttons->addWidget(renameButton);
    buttons->addWidget(deleteButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(MakeTitle("My characters"));
    layout->addWidget(list);
    layout->addLayout(buttons);
    layout->addWidget(backButton, 0, Qt::AlignLeft);
}

void CharactersPage::Refresh()
{
    list->clear();
    const DnD5eRuleset rules;
    const QDir folder(CharactersFolder());
    for (const QString& file : folder.entryList({"*.cfchar"}, QDir::Files, QDir::Name))
    {
        QListWidgetItem* row = new QListWidgetItem(file, list);
        row->setData(Qt::UserRole, folder.filePath(file));
        try
        {
            const auto c = CForgeStorage().LoadCharacter(ToPath(folder.filePath(file)), rules);
            row->setText(ToQt(c->GetInfo().name) + ", level " + QString::number(c->GetLevel()) + " "
                         + ToQt(ToString(c->GetRace())) + " " + ToQt(ToString(c->GetCharacterClass())));
            row->setIcon(QIcon(PortraitFor(*c, 64)));
        }
        catch (const std::exception&)
        {
            // a broken file keeps its file name, so it can still be deleted
        }
    }
}

QString CharactersPage::SelectedFile() const
{
    const QListWidgetItem* row = list->currentItem();
    return row != nullptr ? row->data(Qt::UserRole).toString() : "";
}

void CharactersPage::Create()
{
    Campaign none;   // no stats and no items: the campaign that the character joins decides those
    none.SetRuleset(std::make_unique<DnD5eRuleset>());
    const std::unique_ptr<PlayerCharacter> c = CreateCharacterForm(this, none, nullptr);
    if (c && SaveToMyCharacters(this, *c))
        Refresh();
}

void CharactersPage::Rename()
{
    const QString file = SelectedFile();
    if (file.isEmpty())
    {
        ShowError(this, "Select a character first.");
        return;
    }
    try
    {
        const DnD5eRuleset rules;
        const auto c = CForgeStorage().LoadCharacter(ToPath(file), rules);
        if (!RenameCharacter(this, *c))
            return;
        // The file is named after the character, so it moves along
        const QString renamed = CharactersFolder() + "/" + FileNameFor(ToQt(c->GetInfo().name)) + ".cfchar";
        const bool sameFile = renamed.compare(file, Qt::CaseInsensitive) == 0;
        if (!sameFile && QFile::exists(renamed))
            ShowError(this, "There is already a saved character with this name.");
        else if (!CForgeStorage().SaveCharacter(*c, ToPath(renamed)))
            ShowError(this, "The character could not be saved to " + renamed);
        else if (!sameFile)
            QFile::remove(file);
    }
    catch (const std::runtime_error& error)
    {
        ShowError(this, ToQt(error.what()));
    }
    Refresh();
}

void CharactersPage::Delete()
{
    const QString file = SelectedFile();
    if (file.isEmpty())
    {
        ShowError(this, "Select a character first.");
        return;
    }
    if (!Confirm(this, "Delete \"" + list->currentItem()->text() + "\"? The file goes to the recycle bin."))
        return;
    if (!QFile::moveToTrash(file))
        ShowError(this, "The file could not be deleted: " + file);
    Refresh();
}

void CharactersPage::Import()
{
    if (!ImportCharacterFile(this).isEmpty())
        Refresh();
}

void CharactersPage::Export()
{
    const QString file = SelectedFile();
    if (file.isEmpty())
    {
        ShowError(this, "Select a character first.");
        return;
    }
    const QString target = QFileDialog::getSaveFileName(this, "Export character", QDir::homePath() + "/" + QFileInfo(file).completeBaseName() + ".zip",
                                                        "Zip (*.zip)");
    if (target.isEmpty())
        return;
    try
    {
        ExportFile(file, target, ProjectFolder() + "/assets");
        ShowMessage(this, "Exported", "Saved to " + target);
    }
    catch (const std::runtime_error& error)
    {
        ShowError(this, ToQt(error.what()));
    }
}

} // namespace cforge
