#include "ui/playpage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "persistence/cforgestorage.h"
#include "ui/characterdialog.h"
#include "ui/fightdialog.h"
#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/poi.h"

PlayPage::PlayPage(QWidget* parent)
    : QWidget(parent)
{
    title = MakeTitle("");
    players = new QListWidget;
    quests = new QListWidget;
    quests->setWordWrap(true);
    places = new QListWidget;
    placeDetails = new QLabel;
    placeDetails->setTextFormat(Qt::PlainText);
    placeDetails->setWordWrap(true);
    placeDetails->setAlignment(Qt::AlignTop);

    QPushButton* characterButton = new QPushButton("Open character");
    QPushButton* questButton = new QPushButton("Complete quest");
    fightButton = new QPushButton("Fight");
    searchButton = new QPushButton("Search for items");
    talkButton = new QPushButton("Talk");
    restButton = new QPushButton("Rest");
    QPushButton* back = new QPushButton("Back to menu");

    connect(characterButton, &QPushButton::clicked, this, &PlayPage::OpenCharacter);
    connect(players, &QListWidget::itemDoubleClicked, this, &PlayPage::OpenCharacter);
    connect(questButton, &QPushButton::clicked, this, &PlayPage::CompleteQuest);
    connect(places, &QListWidget::currentRowChanged, this, &PlayPage::ShowPlace);
    connect(fightButton, &QPushButton::clicked, this, &PlayPage::Fight);
    connect(searchButton, &QPushButton::clicked, this, &PlayPage::Search);
    connect(talkButton, &QPushButton::clicked, this, &PlayPage::Talk);
    connect(restButton, &QPushButton::clicked, this, &PlayPage::Rest);
    connect(back, &QPushButton::clicked, this, &PlayPage::BackClicked);

    QHBoxLayout* placeButtons = new QHBoxLayout;
    for (QPushButton* button : {fightButton, searchButton, talkButton, restButton})
        placeButtons->addWidget(button);

    QGridLayout* grid = new QGridLayout;
    grid->addWidget(new QLabel("Players"), 0, 0);
    grid->addWidget(players, 1, 0);
    grid->addWidget(characterButton, 2, 0, Qt::AlignLeft);
    grid->addWidget(new QLabel("Quests"), 0, 1);
    grid->addWidget(quests, 1, 1);
    grid->addWidget(questButton, 2, 1, Qt::AlignLeft);
    grid->addWidget(new QLabel("Places"), 3, 0);
    grid->addWidget(places, 4, 0, 2, 1);
    grid->addWidget(placeDetails, 4, 1);
    grid->addLayout(placeButtons, 5, 1);
    grid->setRowStretch(1, 1);
    grid->setRowStretch(4, 2);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addLayout(grid, 1);
    layout->addWidget(back, 0, Qt::AlignLeft);
}

PlayPage::~PlayPage() = default;

void PlayPage::OpenCampaign(const QString& file)
{
    campaign = CForgeStorage().Load(ToPath(file));
    path = file;
    title->setText(ToQt(campaign->GetName()));
    Refresh();
}

// ---- Showing the campaign ----

void PlayPage::Refresh()
{
    players->clear();
    for (const PlayerCharacter* c : GetPlayers())
        players->addItem(ToQt(c->GetInfo().name) + ", level " + QString::number(c->GetLevel()) + " "
                         + ToQt(ToString(c->GetCharacterClass())) + ", "
                         + (c->IsAlive() ? "health " + QString::number(c->GetHealth()) + "/"
                                               + QString::number(c->GetMaxHealth())
                                         : "down"));

    const int quest = quests->currentRow();
    quests->clear();
    for (const Quest* q : GetShownQuests())
        quests->addItem(ToQt(q->GetTitle()) + (q == campaign->GetMainQuest() ? " (main quest)" : "")
                        + (q->GetStatus() == QuestStatus::COMPLETED ? " - completed" : "") + "\n"
                        + ToQt(q->GetDescription()));
    quests->setCurrentRow(quest);

    const int place = std::max(0, places->currentRow());
    places->blockSignals(true);   // ShowPlace is called once below
    places->clear();
    for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
        places->addItem(ToQt(p->GetName() + " (" + ToString(p->GetKind()) + ")"));
    places->setCurrentRow(std::min(place, places->count() - 1));
    places->blockSignals(false);
    ShowPlace();
}

void PlayPage::ShowPlace()
{
    const POI* place = SelectedPlace();
    for (QPushButton* button : {fightButton, searchButton, talkButton, restButton})
        button->setEnabled(place != nullptr);
    if (place == nullptr)
    {
        placeDetails->setText("This campaign has no places.");
        return;
    }

    const bool danger = !GetOpponents(*place).empty();
    fightButton->setEnabled(danger);
    searchButton->setEnabled(!danger);
    restButton->setEnabled(!danger && place->IsSafeToRest());

    QString text = ToQt(place->Describe());
    if (place->GetBiome() != nullptr)
        text += "\nBiome: " + ToQt(place->GetBiome()->GetName());
    if (danger)
        text += "\nSomeone here wants to fight you!";
    else
        text += place->IsSafeToRest() ? "\nIt is safe to rest here." : "\nIt is not safe to rest here.";

    const std::vector<Character*> here = place->GetCharacters();
    if (!here.empty())
        text += "\n\nWho is here:";
    for (const Character* c : here)
    {
        text += "\n- " + ToQt(c->GetInfo().name);
        if (!c->IsEnemy())   // then it is an NPC
            text += ", " + ToQt(static_cast<const NPC*>(c)->GetRole());
        if (!c->IsAlive())
            text += " (defeated)";
    }
    placeDetails->setText(text);
}

void PlayPage::SaveAndRefresh()
{
    FinishQuests();
    if (!CForgeStorage().Save(*campaign, ToPath(path)))
        ShowError(this, "The campaign could not be saved to " + path);
    Refresh();
}

std::vector<PlayerCharacter*> PlayPage::GetPlayers() const
{
    std::vector<PlayerCharacter*> result;
    for (const std::unique_ptr<Player>& p : campaign->GetPlayers())
    {
        if (p->HasCharacter())
            result.push_back(p->GetCharacter());
    }
    return result;
}

POI* PlayPage::SelectedPlace() const
{
    const int row = places->currentRow();
    return row < 0 ? nullptr : campaign->GetMap().GetPois()[row].get();
}

std::vector<Character*> PlayPage::GetOpponents(const POI& place) const
{
    std::vector<Character*> result;
    const std::vector<PlayerCharacter*> all = GetPlayers();
    for (Character* c : place.GetCharacters())
    {
        if (c->IsAlive() && !all.empty() && c->IsHostileTo(*all.front()))
            result.push_back(c);
    }
    return result;
}

std::vector<Quest*> PlayPage::GetShownQuests() const
{
    std::vector<Quest*> result;
    for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
    {
        if (q.get() == campaign->GetMainQuest())
            result.insert(result.begin(), q.get());   // the main quest is always on top
        else if (q->GetStatus() != QuestStatus::OPEN)
            result.push_back(q.get());
    }
    return result;
}

// ---- What the players can do ----

void PlayPage::Fight()
{
    POI& place = *SelectedPlace();
    std::vector<Character*> fighters;
    for (PlayerCharacter* c : GetPlayers())
    {
        if (c->IsAlive())
            fighters.push_back(c);
    }
    if (fighters.empty())
    {
        ShowError(this, "Everyone is down. Rest somewhere safe or use a potion first.");
        return;
    }
    const std::vector<Character*> opponents = GetOpponents(place);
    fighters.insert(fighters.end(), opponents.begin(), opponents.end());

    FightDialog fight(fighters, campaign->GetRuleset(), this);
    fight.exec();

    if (fight.PlayersLost())
    {
        // Nothing was saved during the fight, so opening the file again undoes it
        QMessageBox::information(this, "CampaignForge", "You wake up as if the fight never happened.");
        try
        {
            OpenCampaign(path);
        }
        catch (const std::runtime_error& error)
        {
            ShowError(this, ToQt(error.what()));
            emit BackClicked();
        }
        return;
    }
    if (fight.PlayersWon())
    {
        for (Character* c : place.GetCharacters())
        {
            if (!c->IsEnemy() || c->IsAlive())
                continue;
            Enemy& enemy = static_cast<Enemy&>(*c);
            TakeLoot(enemy.GetDrops());
            enemy.SetDrops({});   // so it only drops them once
        }
    }
    SaveAndRefresh();
}

void PlayPage::Search()
{
    POI& place = *SelectedPlace();
    if (place.GetDrops().GetDrops().empty())
    {
        QMessageBox::information(this, "CampaignForge", "There is nothing left to find here.");
        return;
    }
    TakeLoot(place.GetDrops());
    place.SetDrops({});   // a place can only be searched once
    SaveAndRefresh();
}

void PlayPage::TakeLoot(const DropTable& drops)
{
    const std::vector<ItemID> found = drops.Roll();
    if (found.empty() && !drops.GetDrops().empty())
        QMessageBox::information(this, "CampaignForge", "You found nothing useful.");

    const std::vector<PlayerCharacter*> all = GetPlayers();
    QStringList names;
    for (const PlayerCharacter* c : all)
        names.append(QString::number(names.size() + 1) + ". " + ToQt(c->GetInfo().name));

    for (ItemID id : found)
    {
        const Item& item = *campaign->GetItem(id);
        bool ok = false;
        const QString name = QInputDialog::getItem(this, "You found something",
                                                   "You found: " + ToQt(item.GetName()) + "\nWho takes it? (Cancel leaves it behind)",
                                                   names, 0, false, &ok);
        if (ok)
            all[names.indexOf(name)]->AddCopy(item);
    }
}

void PlayPage::Talk()
{
    bool anyQuest = false;
    for (const NPC* npc : SelectedPlace()->GetResidents())
    {
        if (!npc->IsAlive() || npc->GetAttitude() == CharacterAttitude::HOSTILE)
            continue;

        for (Quest* q : npc->GetQuests())
        {
            if (q->GetStatus() != QuestStatus::OPEN || q == campaign->GetMainQuest())
                continue;

            anyQuest = true;
            if (Confirm(this, ToQt(npc->GetInfo().name + " has a quest for you: " + q->GetTitle()) + "\n\n"
                                  + ToQt(q->GetDescription()) + "\n\nDo you accept it?"))
                q->SetStatus(QuestStatus::ACTIVE);
        }
    }
    if (!anyQuest)
        QMessageBox::information(this, "CampaignForge", "Nobody here has a quest for you.");
    SaveAndRefresh();
}

void PlayPage::Rest()
{
    for (PlayerCharacter* c : GetPlayers())
        c->SetHealth(c->GetMaxHealth());
    QMessageBox::information(this, "CampaignForge", "Everyone is rested and back to full health.");
    SaveAndRefresh();
}

void PlayPage::OpenCharacter()
{
    const int row = players->currentRow();
    if (row < 0)
    {
        ShowError(this, "Select a player first.");
        return;
    }
    std::vector<PlayerCharacter*> others = GetPlayers();
    PlayerCharacter& character = *others[row];
    others.erase(others.begin() + row);

    CharacterDialog(character, others, campaign->GetRuleset(), this).exec();
    SaveAndRefresh();
}

void PlayPage::CompleteQuest()
{
    const int row = quests->currentRow();
    if (row < 0)
    {
        ShowError(this, "Select a quest first.");
        return;
    }
    Quest& quest = *GetShownQuests()[row];
    if (quest.GetStatus() == QuestStatus::COMPLETED)
        return;

    const Character* target = quest.GetTarget();
    if (!Confirm(this, target == nullptr ? "Did you complete this quest?"
                                         : ToQt(target->GetInfo().name) + " isn't defeated yet. Complete the quest anyway?"))
        return;
    Complete(quest);
    SaveAndRefresh();
}

void PlayPage::FinishQuests()
{
    for (Quest* q : GetShownQuests())
    {
        if (q->GetStatus() != QuestStatus::COMPLETED && q->GetTarget() != nullptr && !q->GetTarget()->IsAlive())
            Complete(*q);
    }
}

void PlayPage::Complete(Quest& quest)
{
    quest.SetStatus(QuestStatus::COMPLETED);
    QString text = "Quest completed: " + ToQt(quest.GetTitle());
    if (&quest == campaign->GetMainQuest())
        text += "\n\nThis was the main quest, so you finished the campaign! You can keep playing if you want.";
    QMessageBox::information(this, "CampaignForge", text);
}
