#include "ui/playerspage.h"

#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "persistence/cforgestorage.h"
#include "ui/characterform.h"
#include "ui/panel.h"
#include "ui/portrait.h"
#include "ui/storydialogs.h"
#include "ui/uihelpers.h"

namespace cforge
{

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
    list->setIconSize({64, 64});
    list->setMaximumHeight(260);   // so the inn stays visible

    createButton = new QPushButton("Create character");
    generateButton = new QPushButton("Generate characters");
    importButton = new QPushButton("Import character");
    QPushButton* saveButton = new QPushButton("Save character");
    QPushButton* renameButton = new QPushButton("Rename");
    QPushButton* removeButton = new QPushButton("Remove player");
    QPushButton* backButton = new QPushButton("Back to menu");
    startButton = new QPushButton("Start campaign");

    connect(createButton, &QPushButton::clicked, this, &PlayersPage::CreateCharacter);
    connect(generateButton, &QPushButton::clicked, this, &PlayersPage::GenerateCharacters);
    connect(importButton, &QPushButton::clicked, this, &PlayersPage::ImportCharacter);
    connect(saveButton, &QPushButton::clicked, this, &PlayersPage::SaveCharacter);
    connect(removeButton, &QPushButton::clicked, this, &PlayersPage::RemovePlayer);
    connect(renameButton, &QPushButton::clicked, this, &PlayersPage::Rename);
    connect(backButton, &QPushButton::clicked, this, &PlayersPage::Back);
    connect(startButton, &QPushButton::clicked, this, &PlayersPage::Start);

    QHBoxLayout* playerButtons = new QHBoxLayout;
    playerButtons->addWidget(createButton);
    playerButtons->addWidget(generateButton);
    playerButtons->addWidget(importButton);
    playerButtons->addStretch();

    // What you can do with the selected player, on its own row so the page fits in the window
    QHBoxLayout* selectedButtons = new QHBoxLayout;
    selectedButtons->addStretch();
    selectedButtons->addWidget(renameButton);
    selectedButtons->addWidget(saveButton);
    selectedButtons->addWidget(removeButton);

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
    layout->addLayout(selectedButtons);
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
        const PlayerCharacter& c = *characters[i].character;
        const std::string& player = characters[i].name;
        list->addItem(new QListWidgetItem(PortraitFor(c, 64), (player.empty() ? "Player " + QString::number(i + 1) : ToQt(player)) + ": " + ToQt(c.GetInfo().name) + ", level "
                      + QString::number(c.GetLevel()) + " " + ToQt(ToString(c.GetRace())) + " "
                      + ToQt(ToString(c.GetCharacterClass()))));
    }

    const int players = static_cast<int>(characters.size());
    const int min = campaign->GetMinPlayers();
    const int max = campaign->GetMaxPlayers();
    count->setText(QString::number(players) + " players (minimum " + QString::number(min) + ", maximum "
                   + QString::number(max) + ")");
    createButton->setEnabled(players < max);
    generateButton->setEnabled(players < max);
    importButton->setEnabled(players < max);
    startButton->setEnabled(players >= min && players <= max);
}

void PlayersPage::CreateCharacter()
{
    std::string player;
    std::unique_ptr<PlayerCharacter> c = CreateCharacterForm(this, *campaign, &player);
    if (!c)
        return;   // cancelled

    characters.push_back({std::move(c), player});
    ShowPlayers();
}

void PlayersPage::GenerateCharacters()
{
    const int room = campaign->GetMaxPlayers() - static_cast<int>(characters.size());
    Panel panel("Who is playing?", this);
    panel.setMinimumWidth(460);
    QPlainTextEdit* field = new QPlainTextEdit;
    field->setTabChangesFocus(true);
    QPushButton* ok = new QPushButton("Create their characters");
    QPushButton* cancel = new QPushButton("Cancel");
    connect(ok, &QPushButton::clicked, &panel, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &panel, &QDialog::reject);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    QVBoxLayout* layout = new QVBoxLayout(&panel);
    layout->addWidget(new QLabel("One name on each line, at most " + QString::number(room) + "."));
    layout->addWidget(field);
    layout->addLayout(buttons);

    while (panel.exec() == QDialog::Accepted)
    {
        QStringList names;
        for (const QString& line : field->toPlainText().split('\n'))
        {
            if (!line.trimmed().isEmpty())
                names.append(line.trimmed());
        }
        if (names.size() > room)
        {
            ShowError(this, "There is only room for " + QString::number(room) + " more.");
            continue;   // ask again, with the names still filled in
        }
        for (const QString& name : names)
            characters.push_back({GenerateCharacter(*campaign), name.toStdString()});
        ShowPlayers();
        return;
    }
}

void PlayersPage::ImportCharacter()
{
    const QStringList files = QDir(charactersFolder).entryList({"*" + CHARACTER_EXTENSION}, QDir::Files, QDir::Name);

    std::vector<Option> options;
    for (const QString& file : files)
    {
        Option option{file.chopped(CHARACTER_EXTENSION.size()), QIcon()};
        try
        {
            const auto c = CForgeStorage().LoadCharacter(ToPath(charactersFolder + "/" + file), campaign->GetRuleset());
            option.text += ", level " + QString::number(c->GetLevel()) + " " + ToQt(ToString(c->GetRace())) + " " + ToQt(ToString(c->GetCharacterClass()));
            option.icon = QIcon(PortraitFor(*c, 64));
        }
        catch (const std::exception&)
        {
            // a broken file only shows its name, choosing it tells what is wrong
        }
        options.push_back(option);
    }
    options.push_back({"From a file...", QIcon()});
    const int choice = AskChoice(this, "Import character", "Who joins the party?", options);
    if (choice < 0)
        return;
    const QString file = choice < files.size() ? charactersFolder + "/" + files[choice] : ImportCharacterFile(this);
    if (file.isEmpty())
        return;

    try
    {
        auto c = CForgeStorage().LoadCharacter(ToPath(file), campaign->GetRuleset());
        if (!c->HasStats())   // made outside a campaign
        {
            if (!ChooseStats(this, *c, *campaign))
                return;
        }
        else if (c->GetInventory().GetItems().empty())
            GiveStartingItems(*c, *campaign);
        characters.push_back({std::move(c), ""});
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
    if (SaveToMyCharacters(this, *characters[row].character))
        ShowMessage(this, "Saved", "The character was saved.");
}

void PlayersPage::Rename()
{
    const int row = list->currentRow();
    if (row < 0)
    {
        ShowError(this, "Select a player first.");
        return;
    }
    if (RenameCharacter(this, *characters[row].character))
        ShowPlayers();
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
    const bool isFirstTry = !characters.empty();
    for (NewPlayer& p : characters)
    {
        PlayerCharacter& character = campaign->AddPlayerCharacter(std::move(p.character));
        character.Lock();   // the backstory can't change once the campaign has started
        Player& player = campaign->AddPlayer(std::make_unique<Player>());
        player.SetName(p.name);
        player.SetCharacter(character);
    }
    characters.clear();
    campaign->SpawnGroups();
    if (isFirstTry)
        campaign->FitEnemiesToPlayers();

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

} // namespace cforge
