#include "ui/playerspage.h"

#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "persistence/cforgestorage.h"
#include "ui/characterform.h"
#include "ui/uihelpers.h"

static const QString CHARACTER_EXTENSION = ".cfchar";

PlayersPage::PlayersPage(const QString& campaignsFolder, const QString& charactersFolder, QWidget* parent)
    : QWidget(parent), campaignsFolder(campaignsFolder), charactersFolder(charactersFolder)
{
    setObjectName("inn");   // the theme gives it the inn as background
    setAttribute(Qt::WA_StyledBackground);

    title = MakeTitle("");
    mainQuest = new QLabel;
    mainQuest->setTextFormat(Qt::PlainText);
    mainQuest->setWordWrap(true);
    count = new QLabel;
    list = new QListWidget;
    list->setMaximumHeight(260);   // so the inn stays visible

    createButton = new QPushButton("Create character");
    importButton = new QPushButton("Import character");
    QPushButton* saveButton = new QPushButton("Save character");
    QPushButton* removeButton = new QPushButton("Remove player");
    QPushButton* backButton = new QPushButton("Back to menu");
    startButton = new QPushButton("Start campaign");

    connect(createButton, &QPushButton::clicked, this, &PlayersPage::CreateCharacter);
    connect(importButton, &QPushButton::clicked, this, &PlayersPage::ImportCharacter);
    connect(saveButton, &QPushButton::clicked, this, &PlayersPage::SaveCharacter);
    connect(removeButton, &QPushButton::clicked, this, &PlayersPage::RemovePlayer);
    connect(backButton, &QPushButton::clicked, this, &PlayersPage::Back);
    connect(startButton, &QPushButton::clicked, this, &PlayersPage::Start);

    QHBoxLayout* playerButtons = new QHBoxLayout;
    playerButtons->addWidget(createButton);
    playerButtons->addWidget(importButton);
    playerButtons->addStretch();
    playerButtons->addWidget(saveButton);
    playerButtons->addWidget(removeButton);

    QHBoxLayout* pageButtons = new QHBoxLayout;
    pageButtons->addWidget(backButton);
    pageButtons->addStretch();
    pageButtons->addWidget(startButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(mainQuest);
    layout->addWidget(count);
    layout->addWidget(list);
    layout->addLayout(playerButtons);
    layout->addStretch();
    layout->addLayout(pageButtons);
}

PlayersPage::~PlayersPage() = default;

void PlayersPage::OpenTemplate(const QString& path)
{
    campaign = CForgeStorage().Load(ToPath(path));
    characters.clear();
    title->setText(ToQt(campaign->GetName()));

    const Quest* quest = campaign->GetMainQuest();
    mainQuest->setVisible(quest != nullptr);
    if (quest != nullptr)
        mainQuest->setText("Main quest: " + ToQt(quest->GetTitle()) + "\n" + ToQt(quest->GetDescription()));
    ShowPlayers();
}

void PlayersPage::ShowPlayers()
{
    list->clear();
    for (std::size_t i = 0; i < characters.size(); i++)
    {
        const PlayerCharacter& c = *characters[i];
        list->addItem("Player " + QString::number(i + 1) + ": " + ToQt(c.GetInfo().name) + ", level "
                      + QString::number(c.GetLevel()) + " " + ToQt(ToString(c.GetRace())) + " "
                      + ToQt(ToString(c.GetCharacterClass())));
    }

    const int players = static_cast<int>(characters.size());
    const int min = campaign->GetMinPlayers();
    const int max = campaign->GetMaxPlayers();
    count->setText(QString::number(players) + " players (minimum " + QString::number(min) + ", maximum "
                   + QString::number(max) + ")");
    createButton->setEnabled(players < max);
    importButton->setEnabled(players < max);
    startButton->setEnabled(players >= min && players <= max);
}

void PlayersPage::CreateCharacter()
{
    std::unique_ptr<PlayerCharacter> c = CreateCharacterForm(this, *campaign);
    if (!c)
        return;   // cancelled

    characters.push_back(std::move(c));
    ShowPlayers();
}

void PlayersPage::ImportCharacter()
{
    const QStringList files = QDir(charactersFolder).entryList({"*" + CHARACTER_EXTENSION}, QDir::Files, QDir::Name);
    if (files.isEmpty())
    {
        ShowError(this, "There are no saved characters yet.");
        return;
    }

    QStringList names;
    for (const QString& file : files)
        names.append(file.chopped(CHARACTER_EXTENSION.size()));

    bool ok = false;
    const QString name = QInputDialog::getItem(this, "Import character", "Character:", names, 0, false, &ok);
    if (!ok)
        return;

    try
    {
        const QString file = charactersFolder + "/" + name + CHARACTER_EXTENSION;
        characters.push_back(CForgeStorage().LoadCharacter(ToPath(file), campaign->GetRuleset()));
    }
    catch (const std::runtime_error& error)
    {
        ShowError(this, ToQt(error.what()));
        return;
    }
    ShowPlayers();
}

void PlayersPage::SaveCharacter()
{
    const int row = list->currentRow();
    if (row < 0)
    {
        ShowError(this, "Select a player first.");
        return;
    }

    const PlayerCharacter& c = *characters[row];
    const QString file = charactersFolder + "/" + FileNameFor(ToQt(c.GetInfo().name)) + CHARACTER_EXTENSION;
    if (QFile::exists(file) && !Confirm(this, "There is already a saved character with this name. Replace it?"))
        return;

    if (CForgeStorage().SaveCharacter(c, ToPath(file)))
        QMessageBox::information(this, "CampaignForge", "The character was saved.");
    else
        ShowError(this, "The character could not be saved to " + file);
}

void PlayersPage::RemovePlayer()
{
    const int row = list->currentRow();
    if (row < 0)
        return;   // nothing selected

    characters.erase(characters.begin() + row);
    ShowPlayers();
}

void PlayersPage::Start()
{
    // The players join the campaign now. If saving failed before, they are already in and
    // 'characters' is empty, so nobody joins twice.
    for (std::unique_ptr<PlayerCharacter>& c : characters)
    {
        PlayerCharacter& character = campaign->AddPlayerCharacter(std::move(c));
        character.Lock();   // the backstory can't change once the campaign has started
        campaign->AddPlayer(std::make_unique<Player>()).SetCharacter(character);
    }
    characters.clear();

    // The same template can be played more than once: "Name", "Name (2)", "Name (3)", ...
    const QString templateName = ToQt(campaign->GetName());
    QString name = templateName;
    for (int number = 2; QFile::exists(campaignsFolder + "/" + FileNameFor(name) + ".cforge"); number++)
        name = templateName + " (" + QString::number(number) + ")";
    campaign->SetName(name.toStdString());   // so you can tell them apart under "Continue campaign"
    const QString file = campaignsFolder + "/" + FileNameFor(name) + ".cforge";

    if (!CForgeStorage().Save(*campaign, ToPath(file)))
    {
        ShowError(this, "The campaign could not be saved to " + file + "\nClick Start campaign to try again.");
        return;
    }
    emit Started(file);
}

void PlayersPage::Back()
{
    if (!characters.empty() && !Confirm(this, "Go back? Characters you didn't save are lost."))
        return;
    emit BackClicked();
}
