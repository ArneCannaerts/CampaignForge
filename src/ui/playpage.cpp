#include "ui/playpage.h"

#include <QDesktopServices>
#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QScrollArea>
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/player.h"
#include "campaign/quest.h"
#include "combat/ability.h"
#include "content/ambience.h"
#include "content/shops.h"
#include "content/travelevents.h"
#include "mechanics/dice/dice.h"
#include "persistence/cforgestorage.h"
#include "ui/characterdialog.h"
#include "ui/fightdialog.h"
#include "ui/icons.h"
#include "ui/mapview.h"
#include "ui/panel.h"
#include "ui/partyview.h"
#include "ui/portrait.h"
#include "ui/puzzledialog.h"
#include "ui/storydialogs.h"
#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/dungeon.h"
#include "world/poi.h"
#include "world/route.h"
#include "world/worldclock.h"

namespace cforge
{

// Which part of a new level everybody gets for it, so it stays worth something in a long campaign
static constexpr double QUEST_XP = 0.15;
static constexpr double STORY_XP = 0.4;   // a chapter of the story
static constexpr double MAIN_QUEST_XP = 0.6;
static constexpr double PUZZLE_XP = 0.1;
static constexpr double DISCOVERY_XP = 0.05;
static constexpr int QUEST_GOLD = 25;
static constexpr int MAIN_QUEST_GOLD = 100;
static constexpr double FIND_DISTANCE = 35;    // on the map: this close to a hidden place you find it
static constexpr double SEE_DISTANCE = 110;    // and this close you see that there is something

PlayPage::PlayPage(QWidget* parent)
    : QWidget(parent)
{
    title = MakeTitle("");
    clock = new QLabel;
    turnSign = new QLabel;
    turnSign->setFont(TitleFont(15));
    turnSign->setTextFormat(Qt::PlainText);
    players = new PartyView;
    quests = new QListWidget;
    quests->setWordWrap(true);
    quests->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    story = new QTextBrowser;
    map = new MapView(MapView::Mode::LOOK);
    placeDetails = new QTextBrowser;   // it scrolls, so a long description doesn't make the map small
    placeDetails->setStyleSheet("QTextBrowser { background: transparent; border: none; padding: 0; }");
    placeDetails->document()->setDocumentMargin(0);
    placeName = new QLabel;
    placeName->setObjectName("heading");
    placeName->setTextFormat(Qt::PlainText);
    placeName->setFont(TitleFont(14));
    placeIcon = new QLabel;
    placeIcon->setAlignment(Qt::AlignTop);

    travelButton = new QPushButton;
    enterButton = new QPushButton;
    leaveButton = new QPushButton;
    prologueButton = new QPushButton("Prologue");

    QPushButton* questButton = new QPushButton("Complete quest");
    splitButton = new QPushButton("Split up");
    restTogetherButton = new QPushButton("Everybody rests");
    startTurnsButton = new QPushButton("Start the turns");
    leaderButton = new QPushButton("Change leader");
    fightButton = new QPushButton("Fight");
    searchButton = new QPushButton("Search for items");
    puzzleButton = new QPushButton("Solve the puzzle");
    talkButton = new QPushButton("Talk");
    shopButton = new QPushButton("Go shopping");
    craftButton = new QPushButton("Craft");
    restButton = new QPushButton("Rest");
    waitButton = new QPushButton("Do nothing");
    endRoundButton = new QPushButton("End the round");
    QPushButton* back = new QPushButton("Back to menu");
    fightButton->setIcon(StandardIcon("weapon"));
    searchButton->setIcon(StandardIcon("map"));
    puzzleButton->setIcon(StandardIcon("key"));
    talkButton->setIcon(StandardIcon("book"));
    shopButton->setIcon(StandardIcon("coins"));
    craftButton->setIcon(StandardIcon("anvil"));
    restButton->setIcon(StandardIcon("camp"));

    splitButton->setIcon(StandardIcon("map"));
    restTogetherButton->setIcon(StandardIcon("camp"));
    startTurnsButton->setIcon(StandardIcon("crown"));

    connect(players, &PartyView::Clicked, this, &PlayPage::OpenCharacter);
    connect(questButton, &QPushButton::clicked, this, &PlayPage::CompleteQuest);
    connect(map, &MapView::PlaceClicked, this, [this](int row)
    {
        selectedPlace = row;
        ShowPlace();
    });
    connect(map, &MapView::PlaceDoubleClicked, this, &PlayPage::Enter);
    connect(map, &MapView::SpotClicked, this, [this](Coordinate position)
    {
        if (OpenPlace() != nullptr)   // next to the buildings, so in the city itself
        {
            SelectPlace(OpenPlace());
            return;
        }
        selectedPlace = -1;
        selectedSpot = position;
        ShowPlace();
    });
    connect(travelButton, &QPushButton::clicked, this, &PlayPage::SendEverybody);
    connect(splitButton, &QPushButton::clicked, this, &PlayPage::SplitUp);
    connect(restTogetherButton, &QPushButton::clicked, this, &PlayPage::RestTogether);
    connect(startTurnsButton, &QPushButton::clicked, this, &PlayPage::StartTurns);
    connect(leaderButton, &QPushButton::clicked, this, [this]()
    {
        ChooseLeader();
        SaveAndRefresh();
    });
    connect(waitButton, &QPushButton::clicked, this, [this]() { EndTurn({GetParty()[current]}, "", 1); });
    connect(endRoundButton, &QPushButton::clicked, this, &PlayPage::EndRound);
    connect(enterButton, &QPushButton::clicked, this, &PlayPage::Enter);
    connect(leaveButton, &QPushButton::clicked, this, &PlayPage::Leave);
    connect(prologueButton, &QPushButton::clicked, this, &PlayPage::ShowPrologue);
    connect(fightButton, &QPushButton::clicked, this, &PlayPage::Fight);
    connect(searchButton, &QPushButton::clicked, this, &PlayPage::Search);
    connect(puzzleButton, &QPushButton::clicked, this, &PlayPage::SolvePuzzle);
    connect(talkButton, &QPushButton::clicked, this, &PlayPage::TalkToSomeone);
    connect(shopButton, &QPushButton::clicked, this, &PlayPage::GoShopping);
    connect(craftButton, &QPushButton::clicked, this, &PlayPage::Craft);
    connect(restButton, &QPushButton::clicked, this, &PlayPage::Rest);
    connect(back, &QPushButton::clicked, this, &PlayPage::BackClicked);

    QHBoxLayout* placeButtons = new QHBoxLayout;
    // The first three while planning, the others during the turns
    for (QPushButton* button : {splitButton, restTogetherButton, startTurnsButton,
                                fightButton, puzzleButton, searchButton, talkButton, shopButton, craftButton, restButton, waitButton})
        placeButtons->addWidget(button);

    QGridLayout* grid = new QGridLayout;
    grid->addWidget(map, 0, 0);
    QVBoxLayout* moveButtons = new QVBoxLayout;
    moveButtons->addWidget(travelButton);
    moveButtons->addWidget(enterButton);
    moveButtons->addWidget(leaveButton);
    moveButtons->addWidget(endRoundButton);
    moveButtons->addStretch();
    QHBoxLayout* placeRow = new QHBoxLayout;
    QWidget* parchment = new QWidget;
    parchment->setObjectName("notice");
    parchment->setAttribute(Qt::WA_StyledBackground);
    QHBoxLayout* details = new QHBoxLayout(parchment);
    details->addWidget(placeIcon);
    QVBoxLayout* texts = new QVBoxLayout;
    texts->setSpacing(2);
    texts->addWidget(placeName);
    QHBoxLayout* textAndFaces = new QHBoxLayout;
    textAndFaces->addWidget(placeDetails, 1);
    texts->addLayout(textAndFaces, 1);
    details->addLayout(texts, 1);
    faces = new QHBoxLayout;
    faces->setSpacing(2);
    textAndFaces->addLayout(faces);
    parchment->setFixedHeight(200);
    placeRow->addWidget(parchment, 5);
    placeRow->addWidget(story, 3);
    story->setMinimumWidth(250);
    story->setFixedHeight(200);
    placeRow->addLayout(moveButtons);
    grid->addLayout(placeRow, 1, 0);
    grid->addLayout(placeButtons, 2, 0);
    QVBoxLayout* side = new QVBoxLayout;
    QScrollArea* party = new QScrollArea;
    party->setWidget(players);
    party->setWidgetResizable(true);
    party->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    party->setMinimumWidth(300);
    side->addWidget(party, 3);
    side->addWidget(new QLabel("Quests"));
    side->addWidget(quests, 2);
    side->addWidget(questButton, 0, Qt::AlignLeft);
    grid->addLayout(side, 0, 1, 3, 1);
    grid->setRowStretch(0, 1);
    grid->setColumnStretch(0, 5);
    grid->setColumnStretch(1, 2);

    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(title);
    top->addStretch();
    top->addWidget(turnSign);
    top->addStretch();
    top->addWidget(clock);
    layout->addLayout(top);
    layout->addLayout(grid, 1);
    QHBoxLayout* pageButtons = new QHBoxLayout;
    pageButtons->addWidget(back);
    pageButtons->addWidget(prologueButton);
    pageButtons->addWidget(leaderButton);
    pageButtons->addStretch();
    layout->addLayout(pageButtons);
}

PlayPage::~PlayPage() = default;

void PlayPage::OpenCampaign(const QString& file)
{
    std::unique_ptr<Campaign> loaded = CForgeStorage().Load(ToPath(file));
    const std::vector<std::unique_ptr<Player>>& everybody = loaded->GetPlayers();
    if (everybody.empty() || std::any_of(everybody.begin(), everybody.end(), [](const std::unique_ptr<Player>& p) { return !p->HasCharacter(); }))
        throw std::runtime_error("This campaign has no players with a character");
    campaign = std::move(loaded);
    path = file;
    title->setText(ToQt(campaign->GetName()));
    map->SetMap(&campaign->GetMap());
    openPlace = -1;
    selectedPlace = PlaceIndex(campaign->GetPartyPlace());
    selectedSpot = campaign->GetPartyPosition();
    for (Player* p : GetParty())
    {
        if (!p->HasPosition())   // a new campaign, or one from before the group could split up
            p->MoveTo(campaign->GetPartyPosition(), campaign->GetPartyPlace());
    }
    stage = Stage::PLANNING;
    current = 0;
    group.clear();
    isDone.assign(GetParty().size(), false);
    page.clear();
    lastRound.clear();
    searched.clear();
    asked.clear();
    failedQuestions.clear();
    wonQuestions.clear();
    story->clear();
    toldTime.clear();
    prologueButton->setVisible(!campaign->GetPrologue().empty() || !campaign->GetPrologueVideo().empty());
    Refresh();
}

void PlayPage::ShowPrologue()
{
    const QString video = ToQt(campaign->GetPrologueVideo());
    if (campaign->GetPrologue().empty() && video.isEmpty())
        return;

    Panel dialog(ToQt(campaign->GetName()), this);
    dialog.resize(640, 480);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QPlainTextEdit* text = new QPlainTextEdit(ToQt(campaign->GetPrologue()));
    text->setReadOnly(true);
    layout->addWidget(text, 1);
    text->setVisible(!campaign->GetPrologue().empty());

    QHBoxLayout* buttons = new QHBoxLayout;
    if (!video.isEmpty())
    {
        QPushButton* watch = new QPushButton("Watch the video");
        connect(watch, &QPushButton::clicked, &dialog, [&]()
        {
            // The video opens in the browser or the video player of this computer
            const bool uploaded = video.startsWith("uploads/");
            const QString file = PicturePath(campaign->GetPrologueVideo());
            const QUrl url = uploaded ? QUrl::fromLocalFile(file) : QUrl(video);
            const bool allowed = uploaded ? QFile::exists(file) : url.scheme() == "https" || url.scheme() == "http";
            if (!allowed || !QDesktopServices::openUrl(url))
                ShowError(&dialog, "The video can't be opened: " + (uploaded ? file : video));
        });
        buttons->addWidget(watch);
    }
    buttons->addStretch();
    QPushButton* begin = new QPushButton("Continue");
    connect(begin, &QPushButton::clicked, &dialog, &QDialog::accept);
    begin->setDefault(true);
    buttons->addWidget(begin);
    layout->addLayout(buttons);
    dialog.exec();
}

// ---- Showing the campaign ----

void PlayPage::Refresh()
{
    std::vector<PartyView::Member> members;
    std::vector<MapView::Traveller> travellers;
    const std::vector<Player*> party = GetParty();
    for (int i = 0; i < static_cast<int>(party.size()); i++)
    {
        const Player& p = *party[i];
        const bool hasTurn = stage == Stage::TURNS && i == current;
        members.push_back({p.GetCharacter(), ToQt(p.GetName()), PlaceName(p), party.size() > 1 && &p == campaign->GetLeader(),
                           hasTurn, isDone[i]});
        travellers.push_back({PortraitFor(*p.GetCharacter(), 68), p.GetPosition(), p.GetPlace(), hasTurn});
    }
    map->SetTravellers(travellers);
    if (stage == Stage::TURNS)
        turnSign->setText(party[current]->GetName().empty() ? ToQt(party[current]->GetCharacter()->GetInfo().name) + "'s turn"
                                                             : ToQt(party[current]->GetName()) + "'s turn");
    else
        turnSign->setText(party.size() > 1 ? "Talk about it. " + DeciderName() + " decides." : QString("Where do you go?"));
    players->Show(members, campaign->GetRuleset());

    const int quest = quests->currentRow();
    quests->clear();
    for (const Quest* q : GetShownQuests())
        quests->addItem(ToQt(q->GetTitle()) + (q == campaign->GetMainQuest() ? " (main quest)" : "")
                        + (q->GetStatus() == QuestStatus::COMPLETED ? " - completed" : "") + "\n"
                        + ToQt(q->GetDescription()) + GoalText(*q));
    quests->setCurrentRow(quest);

    ShowPlace();
}

void PlayPage::ShowPlace()
{
    const POI* place = SelectedPlace();
    const bool isHere = IsHere();
    const int hours = campaign->GetHours();
    const Biome* biome = SelectedBiome();
    const std::vector<Player*> party = GetParty();
    const Player& actor = stage == Stage::TURNS ? *party[current] : *campaign->GetLeader();
    const Weather weather = WeatherAt(hours, campaign->GetMap().GetBiomeAt(actor.GetPosition()));
    clock->setText("Day " + QString::number(DayOf(hours)) + ", " + ToQt(ToString(PartOfDayAt(hours))).toLower() + ". " + ToQt(ToString(weather)) + ".   " + QString::number(campaign->GetGold()) + " gold");
    map->SetHours(hours);
    QStringList talk;
    for (const std::string& line : StreetTalk(PartOfDayAt(hours), weather))
        talk.append(ToQt(line));
    for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
    {
        if (q->GetStatus() == QuestStatus::COMPLETED)
            talk.append(q.get() == campaign->GetMainQuest() ? "Look, the heroes!" : "Is that them?");
    }
    map->SetStreetTalk(talk);
    map->OpenPlace(OpenPlace());
    map->SetSelected(selectedPlace);
    map->SetParty(actor.GetPosition());   // where the line to the selected spot begins
    const bool isNear = std::any_of(party.begin(), party.end(), [this](const Player* p)
    {
        return p->GetPosition().x == SelectedPosition().x && p->GetPosition().y == SelectedPosition().y;
    });
    map->SetSpot(isNear ? std::nullopt : std::optional<Coordinate>(SelectedPosition()));

    const std::vector<POI*> rooms = place != nullptr ? campaign->GetMap().GetPlacesInside(place) : std::vector<POI*>();
    // You can go inside when there is something to see there
    enterButton->setVisible(isNear && place != nullptr && place != OpenPlace()
                            && (std::any_of(rooms.begin(), rooms.end(), [](const POI* p) { return !p->IsHidden(); }) || !place->GetMapImage().empty()));
    leaveButton->setVisible(OpenPlace() != nullptr);
    const bool isPlanning = stage == Stage::PLANNING;
    travelButton->setVisible(isPlanning && !std::all_of(party.begin(), party.end(), [this](const Player* p) { return IsSelected(*p); }));
    const QString who = party.size() > 1 ? "Everybody to " : "Go to ";
    travelButton->setText(who + (place != nullptr ? ToQt(place->GetName()) : QString("this spot")));
    splitButton->setVisible(isPlanning && party.size() > 1);
    restTogetherButton->setVisible(isPlanning);
    restTogetherButton->setText(party.size() > 1 ? "Everybody rests" : "Go to sleep");
    startTurnsButton->setVisible(isPlanning);
    startTurnsButton->setText(party.size() > 1 ? "Start the turns" : "Do something here");
    leaderButton->setVisible(party.size() > 1);
    restTogetherButton->setEnabled(std::none_of(party.begin(), party.end(), [this](const Player* p)
    {
        return p->GetPlace() != nullptr && !GetOpponents(*p->GetPlace()).empty();
    }));
    for (QPushButton* button : {fightButton, searchButton, talkButton, restButton, waitButton, endRoundButton})
        button->setVisible(!isPlanning);
    if (place != nullptr)
        enterButton->setText("Enter " + ToQt(place->GetName()));
    if (OpenPlace() != nullptr)
        leaveButton->setText("Leave " + ToQt(OpenPlace()->GetName()));

    const bool danger = place != nullptr && !GetOpponents(*place).empty();
    const bool hasPuzzle = place != nullptr && place->GetPuzzle() && !place->GetPuzzle()->IsSolved();
    puzzleButton->setVisible(!isPlanning && hasPuzzle);
    puzzleButton->setEnabled(isHere && !danger);
    fightButton->setEnabled(isHere && danger);
    searchButton->setEnabled(isHere && !danger);
    talkButton->setEnabled(isHere && place != nullptr && !place->GetResidents().empty());
    restButton->setEnabled(isHere && !danger);
    shopButton->setVisible(!isPlanning && !GetShops().empty());
    shopButton->setEnabled(isHere && !danger);
    craftButton->setVisible(!isPlanning && !campaign->GetRecipes().empty());
    craftButton->setEnabled(isHere && !danger);
    restButton->setText(place != nullptr && place->IsSafeToRest() ? "Rest" : "Camp in the open");
    searchButton->setText(place != nullptr ? "Search for items" : "Explore this area");

    // The description of the creator, and then what happens there now. The texts can have any character, so they are escaped.
    const int number = hours + (place != nullptr ? static_cast<int>(place->GetName().size()) * 7 : 0);
    QString text = ToQt(LookOf(place, biome)).toHtmlEscaped();
    if (isHere)
        text += "<br><i>" + ToQt(AmbientText(place, biome, hours, number)) + "</i>";
    if (hasPuzzle && !danger)
        text = "<b>There is a puzzle here.</b><br>" + text;
    if (danger)
        text = "<b style='color:#7a1f12'>Someone here wants to fight you!</b><br>" + text;
    else if (place == nullptr || !place->IsSafeToRest())
        text += "<br>It is not safe to rest here.";
    placeDetails->setText(text);
    placeName->setText(place != nullptr ? ToQt(place->GetName()) : biome != nullptr ? ToQt(ToString(biome->GetKind())) : QString("The open road"));
    placeIcon->setPixmap(place != nullptr ? IconFor(*place).pixmap(72, 72) : StandardIcon("map").pixmap(72, 72));

    ShowFaces(isHere && !isPlanning);
}

void PlayPage::ShowFaces(bool isHere)
{
    ClearRow(faces);
    if (SelectedPlace() == nullptr)
        return;
    const std::vector<Character*> here = SelectedPlace()->GetCharacters();
    const int most = 2;
    for (int i = 0; i < std::min<int>(most, static_cast<int>(here.size())); i++)
    {
        const Character* c = here[i];
        QToolButton* face = new QToolButton;
        face->setObjectName("face");
        face->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        face->setIconSize({64, 64});
        face->setIcon(PortraitFor(*c, 64));
        face->setFixedWidth(88);
        face->setText(face->fontMetrics().elidedText(ToQt(c->GetInfo().name), Qt::ElideRight, 80));
        face->setToolTip(ToQt(c->GetInfo().name) + (c->IsAlive() ? "" : " (defeated)"));
        face->setEnabled(c->IsAlive());
        if (isHere && c->IsEnemy())
            connect(face, &QToolButton::clicked, this, &PlayPage::Fight);
        else if (isHere)
            connect(face, &QToolButton::clicked, this, [this, npc = static_cast<const NPC*>(c)]() { TalkTo(*npc); });
        faces->addWidget(face);
    }
    if (here.size() > most)
        faces->addWidget(new QLabel("+" + QString::number(here.size() - most)));
}

void PlayPage::Log(const QString& text)
{
    // A new part of the day is a new heading in the journal
    const int hours = campaign->GetHours();
    const QString time = "Day " + QString::number(DayOf(hours)) + ", " + ToQt(ToString(PartOfDayAt(hours))).toLower();
    if (time != toldTime)
        story->append("<b style='color:#7a1f12'>" + time + "</b>");
    toldTime = time;
    story->append("<span>" + text.toHtmlEscaped() + "</span>");   // the span tells Qt that it is html
    story->moveCursor(QTextCursor::End);   // so the last line can always be seen
}

void PlayPage::Tell(const QString& text)
{
    Log(text);
    page.append(text);
    lastRound.append(text);
}

void PlayPage::ShowPage(const QString& title, const QPixmap& picture)
{
    if (page.isEmpty())
        return;
    const QString text = page.join("\n\n");
    page.clear();
    ReadOut(this, title, text.toHtmlEscaped().replace("\n", "<br>"), picture);
}

void PlayPage::SaveAndRefresh()
{
    FinishQuests();
    RevealPlaces();
    if (!CForgeStorage().Save(*campaign, ToPath(path)))
        ShowError(this, "The campaign could not be saved to " + path);
    Refresh();
}

std::vector<Player*> PlayPage::GetParty() const
{
    std::vector<Player*> result;
    for (const std::unique_ptr<Player>& p : campaign->GetPlayers())
    {
        if (p->HasCharacter())
            result.push_back(p.get());
    }
    return result;
}

static std::vector<PlayerCharacter*> CharactersOf(const std::vector<Player*>& players)
{
    std::vector<PlayerCharacter*> result;
    for (const Player* p : players)
        result.push_back(p->GetCharacter());
    return result;
}

std::vector<PlayerCharacter*> PlayPage::GetPlayers() const
{
    return CharactersOf(GetParty());
}

std::vector<PlayerCharacter*> PlayPage::GetGroup() const
{
    return CharactersOf(group);
}

std::vector<Player*> PlayPage::GetPlayersWith(const Player& player) const
{
    std::vector<Player*> result;
    for (Player* p : GetParty())
    {
        if (p->GetPlace() == player.GetPlace() && p->GetPosition().x == player.GetPosition().x && p->GetPosition().y == player.GetPosition().y)
            result.push_back(p);
    }
    return result;
}

// What the others call this player at the table
static QString NameOf(const Player& player)
{
    return ToQt(player.GetName().empty() ? player.GetCharacter()->GetInfo().name : player.GetName());
}

static QString NamesOf(const std::vector<Player*>& players)
{
    QStringList names;
    for (const Player* p : players)
        names.append(NameOf(*p));
    if (names.size() < 2)
        return names.join("");
    const QString last = names.takeLast();
    return names.join(", ") + " and " + last;
}

QString PlayPage::DeciderName() const
{
    Player* leader = campaign->GetLeader();
    const bool isThere = group.empty() || std::find(group.begin(), group.end(), leader) != group.end();
    return NameOf(isThere ? *leader : *group.front());
}

QString PlayPage::PlaceName(const Player& player) const
{
    if (player.GetPlace() != nullptr)
        return ToQt(player.GetPlace()->GetName());
    const Biome* biome = campaign->GetMap().GetBiomeAt(player.GetPosition());
    return biome != nullptr ? ToQt(biome->GetName()) : QString("the open road");
}

int PlayPage::HoursOf(const Player& player) const
{
    const std::vector<Player*> party = GetParty();
    const auto index = std::find(party.begin(), party.end(), &player) - party.begin();
    return roundStart + spent[index];
}

POI* PlayPage::SelectedPlace() const
{
    const std::vector<std::unique_ptr<POI>>& places = campaign->GetMap().GetPois();
    return selectedPlace >= 0 ? places[selectedPlace].get() : nullptr;
}

Coordinate PlayPage::SelectedPosition() const
{
    const POI* place = SelectedPlace();
    if (place == nullptr)
        return selectedSpot;
    while (place->GetParent() != nullptr)
        place = place->GetParent();
    return place->GetCoordinates();
}

bool PlayPage::IsSelected(const Player& player) const
{
    return player.GetPlace() == SelectedPlace() && player.GetPosition().x == SelectedPosition().x
           && player.GetPosition().y == SelectedPosition().y;
}

bool PlayPage::IsHere() const
{
    const std::vector<Player*> party = GetParty();
    if (stage == Stage::TURNS)
        return IsSelected(*party[current]);
    return std::any_of(party.begin(), party.end(), [this](const Player* p) { return IsSelected(*p); });
}

const Biome* PlayPage::SelectedBiome() const
{
    return campaign->GetMap().GetBiomeAt(SelectedPosition());
}

POI* PlayPage::OpenPlace() const
{
    return openPlace < 0 ? nullptr : campaign->GetMap().GetPois()[openPlace].get();
}

int PlayPage::PlaceIndex(const POI* place) const
{
    const std::vector<std::unique_ptr<POI>>& places = campaign->GetMap().GetPois();
    for (int i = 0; i < static_cast<int>(places.size()); i++)
    {
        if (places[i].get() == place)
            return i;
    }
    return -1;
}

void PlayPage::SelectPlace(const POI* place)
{
    selectedPlace = PlaceIndex(place);
    if (place != OpenPlace())
        openPlace = place != nullptr ? PlaceIndex(place->GetParent()) : -1;
    ShowPlace();
}

void PlayPage::Enter()
{
    if (!enterButton->isVisible())
        return;   // a double click on a place without an inside
    openPlace = selectedPlace;
    ShowPlace();
    if (described.count(OpenPlace()) == 0)
        ReadPlace(OpenPlace(), SelectedPosition());
}

void PlayPage::Leave()
{
    const POI* left = OpenPlace();
    openPlace = -1;
    SelectPlace(left);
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
    std::stable_partition(result.begin(), result.end(), [](const Quest* q) { return q->GetStatus() != QuestStatus::COMPLETED; });
    return result;
}

// ---- The rounds ----

void PlayPage::StartCampaign()
{
    ShowPrologue();
    ChooseLeader();
    StartNextQuests();   // the first chapter
    SaveAndRefresh();
    StartRound();
}

void PlayPage::ChooseLeader()
{
    const std::vector<Player*> party = GetParty();
    if (party.size() < 2)
        return;
    std::vector<Option> options;
    for (const Player* p : party)
        options.push_back({NameOf(*p) + ", who plays " + ToQt(p->GetCharacter()->GetInfo().name), PortraitFor(*p->GetCharacter(), 40)});
    const int choice = AskChoice(this, "Who is the game leader?",
                                 "The leader reads the story out loud and makes the final decision when the group has talked. "
                                 "The leader plays along like everybody else.", options);
    if (choice >= 0)
        campaign->SetLeader(*party[choice]);
}

QStringList PlayPage::GetTopics() const
{
    QStringList topics;
    const std::vector<Player*> party = GetParty();
    std::set<const POI*> dangers;
    bool isSplit = false;
    for (const Player* p : party)
    {
        if (p->GetPlace() != nullptr && !GetOpponents(*p->GetPlace()).empty() && dangers.insert(p->GetPlace()).second)
            topics.append("There is danger in " + PlaceName(*p) + ". Do you fight, or do you leave?");
        isSplit = isSplit || p->GetPlace() != party.front()->GetPlace();
    }
    for (const Player* p : party)
    {
        const PlayerCharacter& c = *p->GetCharacter();
        if (c.GetHealth() * 2 < c.GetMaxHealth())
            topics.append(ToQt(c.GetInfo().name) + " has only " + QString::number(c.GetHealth()) + " of " + QString::number(c.GetMaxHealth())
                          + " hit points left. Is it time to rest?");
    }
    if (isSplit)
        topics.append("You are not together. Do you meet again, or does everybody go on alone?");

    int open = 0;
    for (const Quest* q : GetShownQuests())
    {
        const QString goal = GoalText(*q).mid(7);   // without "\nGoal: "
        if (q->GetStatus() == QuestStatus::COMPLETED || ++open > 3)
            continue;
        topics.append(ToQt(q->GetTitle()) + (goal.isEmpty() ? "" : ": " + goal) + ".");
    }
    const auto& places = campaign->GetMap().GetPois();
    const auto hinted = std::find_if(places.begin(), places.end(), [](const std::unique_ptr<POI>& p) { return p->IsHinted(); });
    if (hinted != places.end())
        topics.append("There is a question mark on your map" + ((*hinted)->GetBiome() != nullptr ? " in " + ToQt((*hinted)->GetBiome()->GetName()) : "")
                      + ". Do you go and look?");
    else if (std::any_of(places.begin(), places.end(), [](const std::unique_ptr<POI>& p) { return p->IsHidden(); }))
        topics.append("There is more out there than your map shows. Ask people, or explore the wilderness.");
    if (open == 0)
        topics.append("You have no quest now. Who could need your help?");
    else if (party.size() > 1)
        topics.append("Who does what? Splitting up is faster, staying together is safer.");
    return topics;
}

void PlayPage::StartRound()
{
    const std::vector<Player*> party = GetParty();
    if (party.empty())
        return;
    stage = Stage::PLANNING;
    group.clear();
    isDone.assign(party.size(), false);
    spent.assign(party.size(), 0);
    turnNumber++;
    roundStart = campaign->GetHours();
    described.clear();
    page.clear();
    hasLost = false;
    const Player& leader = *campaign->GetLeader();
    selectedSpot = leader.GetPosition();
    SelectPlace(leader.GetPlace());
    Refresh();

    QString html;
    const int most = 6;   // the page has to fit on the screen, the rest is still next to the map
    const QStringList happened = lastRound.mid(std::max(0, static_cast<int>(lastRound.size()) - most));
    lastRound.clear();
    if (!happened.isEmpty())
        html += "<b style='color:#7a1f12'>What happened</b><br>" + happened.join("\n").toHtmlEscaped().replace("\n", "<br>") + "<br><br>";
    html += "<b style='color:#7a1f12'>" + QString(party.size() > 1 ? "Talk about it together" : "Think about it") + "</b>";
    for (const QString& topic : GetTopics())
        html += "<br>&bull; " + topic.toHtmlEscaped();
    const QString decided = party.size() > 1 ? DeciderName() + ": \"This is what we do.\"" : QString("I know what to do");
    const int hours = campaign->GetHours();
    ReadOut(this, "Day " + QString::number(DayOf(hours)) + ", " + ToQt(ToString(PartOfDayAt(hours))).toLower() + ": what do you do next?",
            html, StandardIcon("camp").pixmap(110, 110), {{decided, QIcon()}});
}

void PlayPage::SendEverybody()
{
    Send(GetParty(), SelectedPlace(), SelectedPosition());
    if (hasLost)
    {
        StartRound();
        return;
    }
    SaveAndRefresh();
    const Player& leader = *campaign->GetLeader();
    if (IsSelected(leader) && described.count(leader.GetPlace()) == 0)   // they walked to another building
        ReadPlace(leader.GetPlace(), leader.GetPosition());
}

void PlayPage::SplitUp()
{
    // Everything around the players, what is selected on the map, and the spots in the wild where somebody is
    struct Target { POI* place; Coordinate position; };
    std::vector<Target> targets;
    std::vector<Option> places;
    const std::vector<Player*> party = GetParty();
    auto add = [&](POI* place, Coordinate position, const QString& name)
    {
        targets.push_back({place, position});
        places.push_back({name, place != nullptr ? IconFor(*place) : StandardIcon("map")});
    };
    for (const std::unique_ptr<POI>& place : campaign->GetMap().GetPois())
    {
        const POI* outside = place.get();   // the town or dungeon that it lies in
        bool isKnown = !place->IsHidden();
        while (outside->GetParent() != nullptr)
        {
            outside = outside->GetParent();
            isKnown = isKnown && !outside->IsHidden();
        }
        if (!isKnown)
            continue;
        const Coordinate position = outside->GetCoordinates();
        const bool isNear = std::any_of(party.begin(), party.end(), [&](const Player* p)
        {
            return p->GetPosition().x == position.x && p->GetPosition().y == position.y;
        });
        if (isNear || place.get() == SelectedPlace())
            add(place.get(), position, ToQt((place->GetParent() != nullptr ? place->GetParent()->GetName() + ": " : "") + place->GetName()));
    }
    auto find = [&](const POI* place, Coordinate position)
    {
        for (int i = 0; i < static_cast<int>(targets.size()); i++)
        {
            if (targets[i].place == place && targets[i].position.x == position.x && targets[i].position.y == position.y)
                return i;
        }
        return -1;
    };
    std::vector<int> now;
    std::vector<Option> names;
    for (const Player* p : party)
    {
        if (find(p->GetPlace(), p->GetPosition()) < 0)
            add(p->GetPlace(), p->GetPosition(), "Stay in " + PlaceName(*p));
        now.push_back(find(p->GetPlace(), p->GetPosition()));
        names.push_back({NameOf(*p), PortraitFor(*p->GetCharacter(), 64)});
    }
    if (find(SelectedPlace(), SelectedPosition()) < 0)
        add(SelectedPlace(), SelectedPosition(), "The spot that you selected on the map");

    const std::optional<std::vector<int>> chosen = AskPlaces(this, "Talk about it, then " + DeciderName() + " sends everybody somewhere. "
                                                             "For a place far away, select it on the map first.", names, places, now);
    if (!chosen)
        return;
    for (int target = 0; target < static_cast<int>(targets.size()); target++)
    {
        std::vector<Player*> who;
        for (std::size_t i = 0; i < party.size(); i++)
        {
            if ((*chosen)[i] == target)
                who.push_back(party[i]);
        }
        Send(who, targets[target].place, targets[target].position);
        if (hasLost)
        {
            StartRound();
            return;
        }
    }
    SaveAndRefresh();
    StartTurns();
}

void PlayPage::Send(const std::vector<Player*>& who, POI* place, Coordinate position)
{
    std::vector<Player*> walking;      // to another room or building, that takes no time
    std::vector<Player*> travelling;
    for (Player* p : who)
    {
        const bool isNear = p->GetPosition().x == position.x && p->GetPosition().y == position.y;
        if (!isNear)
            travelling.push_back(p);
        else if (p->GetPlace() != place)
            walking.push_back(p);
    }
    for (Player* p : walking)
        p->MoveTo(position, place);
    if (!walking.empty())
        Log(NamesOf(walking) + (walking.size() > 1 ? " go to " : " goes to ") + PlaceName(*walking.front()) + ".");

    while (!travelling.empty())   // who leaves from the same spot travels together
    {
        const Coordinate from = travelling.front()->GetPosition();
        std::vector<Player*> together;
        std::vector<Player*> others;
        for (Player* p : travelling)
            (p->GetPosition().x == from.x && p->GetPosition().y == from.y ? together : others).push_back(p);
        Travel(together, place, position);
        if (hasLost)   // the campaign was opened again, so these players don't exist any more
            return;
        travelling = others;
    }
}

void PlayPage::StartTurns()
{
    stage = Stage::TURNS;
    NextTurn();
}

void PlayPage::NextTurn()
{
    const auto next = std::find(isDone.begin(), isDone.end(), false);
    if (next == isDone.end())
    {
        EndRound();
        return;
    }
    current = static_cast<int>(next - isDone.begin());
    turnNumber++;
    const Player& player = *GetParty()[current];
    selectedSpot = player.GetPosition();
    SelectPlace(player.GetPlace());
    Refresh();
    AskTurn();
}

void PlayPage::AskTurn()
{
    const Player& player = *GetParty()[current];
    const PlayerCharacter& character = *player.GetCharacter();
    const POI* place = player.GetPlace();
    const Biome* biome = SelectedBiome();
    const bool danger = place != nullptr && !GetOpponents(*place).empty();

    // Only the first one in a place reads its description
    QString html = "<b>" + PlaceName(player).toHtmlEscaped() + "</b><br>";
    if (described.insert(place).second)
        html += ToQt(LookOf(place, biome)).toHtmlEscaped() + "<br><br>";
    html += "<i>" + ToQt(AmbientText(place, biome, HoursOf(player), HoursOf(player) + current)) + "</i><br><br>";
    html += WhoIsIn(place).toHtmlEscaped();
    std::vector<Player*> others = GetPlayersWith(player);
    others.erase(std::find(others.begin(), others.end(), &player));
    if (!others.empty())
        html += "With you: " + NamesOf(others).toHtmlEscaped() + ". ";
    else if (GetParty().size() > 1)
        html += "You are alone here. ";
    html += "<b>What do you do?</b>";

    const QString rest = place != nullptr && place->IsSafeToRest() ? "Rest until the morning" : "Camp in the open, that is not safe";
    std::vector<Option> options;
    std::vector<std::function<void()>> actions;
    auto add = [&](const QString& text, const char* icon, std::function<void()> action)
    {
        options.push_back({text, StandardIcon(icon)});
        actions.push_back(action);
    };
    if (danger)
        add("Fight! Everybody who is here joins", "weapon", [this]() { Fight(); });
    if (place != nullptr && place->GetPuzzle() && !place->GetPuzzle()->IsSolved() && !danger)
        add("Solve the puzzle, everybody who is here can help", "key", [this]() { SolvePuzzle(); });
    if (talkButton->isEnabled())
        add("Talk to somebody", "book", [this]() { TalkToSomeone(); });
    if (shopButton->isEnabled() && !GetShops().empty())
        add("Go shopping", "coins", [this]() { GoShopping(); });
    if (craftButton->isEnabled() && !campaign->GetRecipes().empty())
        add("Craft something", "anvil", [this]() { Craft(); });
    if (!danger)
    {
        if (searched.count({&character, place}) == 0)
            add(place != nullptr ? "Search for items" : "Explore this area", "map", [this]() { Search(); });
        add(rest, "camp", [this]() { Rest(); });
    }
    add("Do nothing", "lantern", [this]() { EndTurn({GetParty()[current]}, "", 1); });
    options.push_back({"Look around on the map first", QIcon()});   // closes this, the buttons under the map do the same

    const int choice = ReadOut(this, NameOf(player) + (player.GetName().empty() ? "" : " (" + ToQt(character.GetInfo().name) + ")") + ", it is your turn!",
                               html, PortraitFor(character, 170), options);
    if (choice < 0 || choice >= static_cast<int>(actions.size()))
        return;
    const int before = turnNumber;
    actions[choice]();
    if (turnNumber == before)   // they changed their mind, so ask again
        AskTurn();
}

void PlayPage::EndTurn(const std::vector<Player*>& who, const QString& title, int hours)
{
    const std::vector<Player*> party = GetParty();
    for (std::size_t i = 0; i < party.size(); i++)
    {
        if (std::find(who.begin(), who.end(), party[i]) == who.end())
            continue;
        isDone[i] = true;
        spent[i] += hours;
    }
    ShowPage(title, PortraitFor(*who.front()->GetCharacter(), 150));
    SaveAndRefresh();
    NextTurn();
}

void PlayPage::EndRound()
{
    // Everybody did something at the same time, so the round lasts as long as who needed the most time
    const int longest = std::max(1, *std::max_element(spent.begin(), spent.end()));
    campaign->PassTime(std::max(0, roundStart + longest - campaign->GetHours()));
    stage = Stage::PLANNING;
    SaveAndRefresh();
    StartRound();
}

// ---- What the players can do ----

void PlayPage::Fight()
{
    POI& place = *SelectedPlace();
    group = GetPlayersWith(*GetParty()[current]);
    const std::vector<Character*> opponents = GetOpponents(place);

    // The end of the main quest is always a real fight
    const Quest* mainQuest = campaign->GetMainQuest();
    const bool isMainFight = mainQuest != nullptr
                             && std::any_of(opponents.begin(), opponents.end(), [mainQuest](const Character* c)
    {
        const std::vector<const Character*>& targets = mainQuest->GetTargets();
        return std::find(targets.begin(), targets.end(), c) != targets.end();
    });

    QStringList names;
    for (const Character* c : opponents)
        names.append(ToQt(c->GetInfo().name));
    std::vector<Option> options = {{"Attack!", StandardIcon("weapon")}, {"Sneak up on them (Stealth)", StandardIcon("cloak")}};
    if (!isMainFight)
        options.push_back({"Scare them off (Intimidation)", StandardIcon("skeleton")});
    const QString advice = group.size() > 1 ? "\n\nTalk about it together. " + DeciderName() + " decides."
                           : GetParty().size() > 1 ? QString("\n\nYou are alone here, nobody can help you!") : QString();
    const int choice = AskChoice(this, "How do you do this?", "In front of you: " + names.join(", ") + "." + advice, options);
    if (choice < 0)
        return;

    Surprise surprise = Surprise::NOBODY;
    if (choice == 1)
    {
        const std::optional<SkillRoll> roll = RollSkill(this, "Sneak up", "You move closer, one step at a time. One dry branch is enough to give you away.",
                                                        Skill::STEALTH, DifficultyHere(), GetGroup(), campaign->GetRuleset(), true);
        if (!roll)
            return;
        surprise = roll->success ? Surprise::OPPONENTS : Surprise::NOBODY;
        Tell(ToQt(roll->who->GetInfo().name) + (roll->success ? " leads you closer without a sound." : " steps on a branch. So much for the surprise!"));
    }
    else if (choice == 2)
    {
        const int needed = DifficultyHere() + static_cast<int>(opponents.size());
        const std::optional<SkillRoll> roll = RollSkill(this, "Scare them off", "You step forward and make yourself as big as you can.",
                                                        Skill::INTIMIDATION, needed, GetGroup(), campaign->GetRuleset(), true);
        if (!roll)
            return;
        if (roll->success)
        {
            // They are beaten without a blow: the quests, the XP and what they leave behind count
            int xp = 0;
            for (Character* c : opponents)
            {
                xp += c->GetXpReward(campaign->GetRuleset());
                c->SetHealth(0);
            }
            Tell(ToQt(roll->who->GetInfo().name) + " roars, and they drop everything and run!");
            GiveXp(xp / static_cast<int>(group.size()), GetGroup());
            CollectDrops(place);
            EndTurn(group, "They run away!", 1);
            return;
        }
        surprise = Surprise::PLAYERS;   // they laugh, and strike first
        Tell("They are not impressed by " + ToQt(roll->who->GetInfo().name) + " and strike first!");
    }

    const bool isOutside = place.GetKind() == POIKind::ENEMIES && place.GetParent() == nullptr;
    const Biome* scenery = isOutside || place.GetKind() == POIKind::CITY ? place.GetBiome() : nullptr;
    const Result result = FightAgainst(opponents, scenery, surprise);
    if (result == Result::LOST)
    {
        StartRound();
        return;
    }
    if (result == Result::WON)
        CollectDrops(place);
    EndTurn(group, result == Result::WON ? "Victory!" : "You run away", 1);
}

void PlayPage::CollectDrops(POI& place)
{
    for (Character* c : place.GetCharacters())
    {
        if (!c->IsEnemy() || c->IsAlive())
            continue;
        Enemy& enemy = static_cast<Enemy&>(*c);
        const DropTable left = TakeLoot(enemy.GetDrops());
        enemy.SetDrops({});   // so it only drops them once
        DropTable here = place.GetDrops();
        for (const auto& [id, chance] : left.GetDrops())
        {
            if (!here.Contains(id))
                here.Add(id, chance);
        }
        place.SetDrops(here);
    }
}

PlayPage::Result PlayPage::FightAgainst(const std::vector<Character*>& opponents, const Biome* scenery, Surprise surprise)
{
    std::vector<Character*> fighters;
    std::map<const Character*, QString> playedBy;
    for (const Player* p : group)
    {
        PlayerCharacter* c = p->GetCharacter();
        if (!c->IsAlive())
            c->SetHealth(1);   // from a campaign that was saved before you got back up after a fight
        fighters.push_back(c);
        playedBy[c] = ToQt(p->GetName());
    }
    fighters.insert(fighters.end(), opponents.begin(), opponents.end());

    const std::vector<int> levels = GetLevels();
    FightDialog fight(fighters, campaign->GetRuleset(),
                      scenery != nullptr ? std::optional<BiomeKind>(scenery->GetKind()) : std::nullopt, surprise, playedBy, this);
    fight.exec();

    if (fight.PlayersLost())
    {
        // Nothing was saved during the fight, so opening the file again undoes it
        ReadOut(this, "Everything goes dark", "You wake up as if the fight never happened.<br><br>Talk about it: what will you do differently?",
                StandardIcon("skeleton").pixmap(110, 110));
        hasLost = true;
        try
        {
            OpenCampaign(path);
            Log("You wake up as if the fight never happened.");
        }
        catch (const std::runtime_error& error)
        {
            ShowError(this, ToQt(error.what()));
            emit BackClicked();
        }
        return Result::LOST;
    }

    // Who was down when the others ran away is carried along
    for (PlayerCharacter* c : GetGroup())
    {
        if (!c->IsAlive())
            c->SetHealth(1);
    }
    Tell(fight.PlayersWon() ? "You won the fight." : "You ran away.");
    if (fight.PlayersWon())
    {
        int gold = 0;
        for (std::size_t i = 0; i < opponents.size(); i++)
            gold += Dice::RollDice(DiceTypes::D6);
        campaign->AddGold(gold);
        Tell("In their pockets you find " + QString::number(gold) + " gold.");
    }
    CelebrateLevels(levels);
    return fight.PlayersWon() ? Result::WON : Result::RAN_AWAY;
}

int PlayPage::DifficultyHere() const
{
    // 12 is normal. The difficulty of a dungeon also counts in its rooms.
    const POI* place = SelectedPlace();
    while (place != nullptr && place->GetParent() != nullptr)
        place = place->GetParent();
    if (place == nullptr || place->GetKind() != POIKind::DUNGEON)
        return 12;
    return std::min(20, 11 + static_cast<const Dungeon&>(*place).GetDifficulty());
}

void PlayPage::Search()
{
    POI* place = SelectedPlace();
    const bool isDungeon = DifficultyHere() != 12 || (place != nullptr && place->GetKind() == POIKind::DUNGEON);

    // Everybody can try it once, until they rest
    Player& player = *GetParty()[current];
    const std::vector<PlayerCharacter*> who = {player.GetCharacter()};
    group = GetPlayersWith(player);   // they share what is found
    if (searched.count({who.front(), place}) != 0)
    {
        ShowMessage(this, "Nothing more to find", "You already looked here. Rest first, or let somebody else try.");
        return;
    }

    if (place == nullptr)
    {
        const std::optional<SkillRoll> roll = RollSkill(this, "Explore this area", "You leave the path and look behind every hill. What does this land hide?",
                                                        Skill::SURVIVAL, 12, who, campaign->GetRuleset(), true);
        if (!roll)
            return;
        searched.insert({roll->who, nullptr});
        if (roll->success)
        {
            for (PlayerCharacter* c : GetGroup())
                c->Heal(Dice::RollDice(DiceTypes::D6) + 1);
            Tell(ToQt(roll->who->GetInfo().name) + " finds berries and herbs. Everybody here feels better.");
            POI* nearest = nullptr;
            for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
            {
                if (p->GetHiddenUntil() == HiddenUntil::EXPLORED && p->GetParent() == nullptr
                    && Distance(p->GetCoordinates(), player.GetPosition()) <= 1.5 * SEE_DISTANCE
                    && (nearest == nullptr || Distance(p->GetCoordinates(), player.GetPosition()) < Distance(nearest->GetCoordinates(), player.GetPosition())))
                    nearest = p.get();
            }
            if (nearest != nullptr)
                Discover(*nearest);
            else
            {
                const int gold = Dice::RollDice(DiceTypes::D6) + Dice::RollDice(DiceTypes::D6);
                campaign->AddGold(gold);
                Tell("Under a stone lies an old purse with " + QString::number(gold) + " gold.");
            }
        }
        else
            Tell(ToQt(roll->who->GetInfo().name) + " finds nothing but mud.");
        EndTurn({&player}, "In the wild", 1);
        return;
    }

    const std::optional<SkillRoll> roll = RollSkill(this, "Search " + ToQt(place->GetName()), "You look behind, under and inside everything.",
                                                    Skill::INVESTIGATION, DifficultyHere(), who, campaign->GetRuleset(), true);
    if (!roll)
        return;
    const QString name = ToQt(roll->who->GetInfo().name);
    searched.insert({roll->who, place});
    if (!roll->success)
    {
        if (isDungeon)
        {
            // It hurts, but nobody goes down from it
            const int damage = Dice::RollDice(DiceTypes::D4);
            roll->who->SetHealth(std::max(1, roll->who->GetHealth() - damage));
            Tell(name + " finds a trap instead: " + QString::number(damage) + " damage.");
        }
        else
            Tell(name + " finds nothing. Maybe somebody else has better eyes.");
        EndTurn({&player}, ToQt(place->GetName()), 1);
        return;
    }

    std::vector<POI*> rooms = campaign->GetMap().GetPlacesInside(place);
    rooms.erase(std::remove_if(rooms.begin(), rooms.end(), [](const POI* p) { return p->GetHiddenUntil() != HiddenUntil::EXPLORED; }), rooms.end());
    for (POI* room : rooms)
    {
        Tell(name + " feels cold air from behind the wall. There is a hidden way in!");
        Discover(*room);
    }
    if (place->GetDrops().GetDrops().empty() && rooms.empty())
        Tell(name + " looks everywhere, but there is nothing left to find here.");
    place->SetDrops(TakeLoot(place->GetDrops()));   // the items can only be found once
    if (place->GetDrops().GetDrops().empty())
    {
        for (const PlayerCharacter* c : GetPlayers())
            searched.insert({c, place});   // now everything is found
    }

    for (Quest* q : GetShownQuests())
    {
        if (q->GetGoal() == QuestGoal::SEARCH_PLACE && q->GetPlace() == place)
            ReachGoal(*q);
    }
    EndTurn({&player}, ToQt(place->GetName()), 1);
}

void PlayPage::SolvePuzzle()
{
    POI& place = *SelectedPlace();
    group = GetPlayersWith(*GetParty()[current]);
    const PuzzleResult result = PlayPuzzle(this, *place.GetPuzzle(), GetGroup(), campaign->GetRuleset());
    if (!result.isSolved && result.mistakes == 0)
        return;   // they only looked at it
    if (result.mistakes > 0 && DifficultyHere() != 12)   // in a dungeon a mistake is never free
    {
        HurtGroup();
        Tell("The walls don't like wrong answers. Everybody loses a bit of health.");
    }
    if (result.isSolved)
    {
        place.SolvePuzzle();
        Tell("You solved the puzzle!");
        GiveXp(XpForPart(PUZZLE_XP), GetGroup());
        for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
        {
            if (p->GetRevealPlace() != &place)
                continue;
            p->Reveal();
            Tell("New on your map: " + ToQt(p->GetName()) + ".");
        }
    }
    else
        Tell("You leave the puzzle for now.");
    EndTurn(group, ToQt(place.GetName()), 1);
}

DropTable PlayPage::TakeLoot(const DropTable& drops)
{
    std::vector<ItemID> found = drops.Roll();
    // Without the item that reveals a place nobody could ever get there, so that one doesn't depend on luck
    for (const auto& [id, chance] : drops.GetDrops())
    {
        const auto& places = campaign->GetMap().GetPois();
        if (std::find(found.begin(), found.end(), id) == found.end()
            && std::any_of(places.begin(), places.end(), [id = id](const std::unique_ptr<POI>& p) { return p->GetHiddenUntil() == HiddenUntil::ITEM && p->GetRevealItem() == id; }))
            found.push_back(id);
    }
    if (found.empty() && !drops.GetDrops().empty())
        ShowMessage(this, "Loot", "You found nothing useful.");

    const std::vector<PlayerCharacter*> all = GetGroup();
    std::vector<Option> options;
    for (const PlayerCharacter* c : all)
        options.push_back({ToQt(c->GetInfo().name), PortraitFor(*c, 40)});
    options.push_back({"Leave it here", QIcon()});

    DropTable left;
    for (ItemID id : found)
    {
        const Item& item = *campaign->GetItem(id);
        const int choice = AskChoice(this, "You found: " + ToQt(item.GetName()),
                                     (item.GetDesc().empty() ? "" : ToQt(item.GetDesc()) + "\n") + (all.size() > 1 ? "Who takes it? " + DeciderName() + " decides." : QString("Do you take it?")), options);
        if (choice < 0 || choice >= static_cast<int>(all.size()))
        {
            left.Add(id, 100);
            continue;
        }
        all[choice]->AddCopy(item);
        Tell(ToQt(all[choice]->GetInfo().name) + " takes: " + ToQt(item.GetName()) + ".");
    }
    return left;
}

// ---- Talking ----

void PlayPage::TalkToSomeone()
{
    std::vector<const NPC*> here;
    std::vector<Option> options;
    for (const NPC* npc : SelectedPlace()->GetResidents())
    {
        if (!npc->IsAlive() || npc->GetAttitude() == CharacterAttitude::HOSTILE)
            continue;
        here.push_back(npc);
        options.push_back({ToQt(npc->GetInfo().name + ", " + npc->GetRole()), PortraitFor(*npc, 40)});
    }
    if (here.empty())
    {
        ShowMessage(this, "Silence", "Nobody here wants to talk to you.");
        return;
    }
    const int choice = here.size() == 1 ? 0 : AskChoice(this, "Talk", "Who do you want to talk to?", options);
    if (choice >= 0)
        TalkTo(*here[choice]);
}

QString PlayPage::Greeting(const NPC& npc) const
{
    // People remember what you did, first for them and then for somebody else
    const std::vector<Quest*>& given = npc.GetQuests();
    const Quest* famous = nullptr;
    for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
    {
        if (q->GetStatus() != QuestStatus::COMPLETED)
            continue;
        if (std::find(given.begin(), given.end(), q.get()) != given.end())
            return "There you are! I tell everybody what you did for me. How can I help you, my friends?";
        famous = q.get();
    }
    if (!npc.GetGreeting().empty())
        return ToQt(npc.GetGreeting());
    const bool isFriendly = npc.GetAttitude() == CharacterAttitude::FRIENDLY;
    if (famous != nullptr)
        return (isFriendly ? "So you are the ones from \"" : "They say it was you. \"") + ToQt(famous->GetTitle())
               + (isFriendly ? "\"! The whole land talks about it. Sit down, sit down!" : "\", right? Hm. Not bad.");
    if (PartOfDayAt(campaign->GetHours()) == PartOfDay::NIGHT)
        return isFriendly ? "At this hour? Come in, quickly, before something follows you."
                          : "Do you know how late it is? This had better be important.";
    return isFriendly ? "Ah, travellers! Good to see a friendly face. What can I do for you?"
                      : "Hm. You are not from around here. What do you want?";
}

void PlayPage::TalkTo(const NPC& npc)
{
    Player& player = *GetParty()[current];
    group = GetPlayersWith(player);
    QString speech = Greeting(npc);
    bool didSomething = false;   // only saying hello and goodbye doesn't take your turn
    while (true)
    {
        // The options change during the talk, so they are made again every time
        std::vector<Option> options;
        std::vector<Quest*> topics;
        for (Quest* q : npc.GetQuests())
        {
            const bool isReady = q->GetStatus() == QuestStatus::RETURNING;
            if (!isReady && (q->GetStatus() != QuestStatus::OPEN || q == campaign->GetMainQuest() || !q->IsAvailable()))
                continue;
            topics.push_back(q);
            options.push_back({isReady ? "It is done: " + ToQt(q->GetTitle()) : "Do you have work for us? (" + ToQt(q->GetTitle()) + ")",
                               StandardIcon(isReady ? "coins" : "letter")});
        }
        const int question = static_cast<int>(options.size());
        std::vector<int> questions;   // the numbers of the topics that are offered
        for (int i = 0; i < static_cast<int>(npc.GetTopics().size()); i++)
        {
            const Topic& topic = npc.GetTopics()[i];
            if (failedQuestions.count({player.GetCharacter(), &npc, i}) != 0 && wonQuestions.count({&npc, i}) == 0)
                continue;   // not again before they rested
            const bool needsRoll = topic.skill && wonQuestions.count({&npc, i}) == 0;
            questions.push_back(i);
            options.push_back({ToQt(topic.question) + (needsRoll ? " (" + ToQt(ToString(*topic.skill)) + ")" : QString()),
                               StandardIcon(topic.place != nullptr && topic.place->IsHidden() ? "map" : "book")});
        }
        const int rumour = static_cast<int>(options.size());
        options.push_back({"What do people say around here?", StandardIcon("book")});
        const int help = asked.count({player.GetCharacter(), &npc}) == 0 ? rumour + 1 : -2;
        if (help > 0)
            options.push_back({"Can you help us? (Persuasion)", StandardIcon("crown")});
        options.push_back({"Goodbye", QIcon()});

        const int choice = Talk(this, npc, speech, options);
        if (choice >= question && choice < rumour)
        {
            const int number = questions[choice - question];
            const Topic& topic = npc.GetTopics()[number];
            bool answers = true;
            if (topic.skill && wonQuestions.count({&npc, number}) == 0)
            {
                const std::optional<SkillRoll> roll = RollSkill(this, ToQt(topic.question), ToQt(npc.GetInfo().name) + " looks at you and waits.",
                                                                *topic.skill, topic.needed, {player.GetCharacter()}, campaign->GetRuleset(), true);
                if (!roll)
                    continue;
                answers = roll->success;
                if (answers)
                    wonQuestions.insert({&npc, number});
                else
                    failedQuestions.insert({player.GetCharacter(), &npc, number});
            }
            speech = answers ? ToQt(topic.answer)
                             : ToQt(topic.failure.empty() ? "I have nothing to say about that." : topic.failure);
            Tell(ToQt(npc.GetInfo().name) + " says: \"" + speech + "\"");
            if (answers && topic.place != nullptr && topic.place->IsHidden())
            {
                Discover(*topic.place);
                didSomething = true;
                SaveAndRefresh();
            }
        }
        else if (choice >= 0 && choice < question)
        {
            Quest& quest = *topics[choice];
            if (quest.GetStatus() == QuestStatus::RETURNING)
            {
                HandIn(quest);
                speech = quest.GetStatus() == QuestStatus::COMPLETED ? "You really did it! I won't forget this."
                                                                     : "But where is it? Come back when you have it.";
            }
            else if (Talk(this, npc, ToQt(quest.GetDescription()) + (group.size() > 1 ? "\n\nTalk about it together. " + DeciderName() + " decides." : ""),
                          {{"We will do it", QIcon()}, {"Not now", QIcon()}}) == 0)
            {
                quest.SetStatus(QuestStatus::ACTIVE);
                Tell("New quest: " + ToQt(quest.GetTitle()) + ". " + ToQt(quest.GetDescription()));
                speech = "Thank you. Be careful out there!";
            }
            else
                speech = "A pity. You know where to find me.";
            SaveAndRefresh();
        }
        else if (choice == rumour)
        {
            speech = GetRumour();
            Tell(ToQt(npc.GetInfo().name) + " says: \"" + speech + "\"");
        }
        else if (choice == help)
        {
            const std::optional<SkillRoll> roll = RollSkill(this, "Ask for help", ToQt(npc.GetInfo().name) + " listens, with folded arms.", Skill::PERSUASION,
                                                            npc.GetAttitude() == CharacterAttitude::FRIENDLY ? 11 : 14,
                                                            {player.GetCharacter()}, campaign->GetRuleset(), true);
            if (!roll)
                continue;
            asked.insert({player.GetCharacter(), &npc});
            if (roll->success)
            {
                roll->who->SetInspiration(true);
                for (PlayerCharacter* c : GetGroup())
                    c->SetHealth(c->GetMaxHealth());
                speech = "For you? Of course. Sit down, eat something, and let me look at those wounds. And you, "
                         + ToQt(roll->who->GetInfo().name) + ": I believe in you.";
                Tell(ToQt(npc.GetInfo().name) + " takes care of you. " + ToQt(roll->who->GetInfo().name) + " is inspired.");
            }
            else
            {
                speech = "Nice words, but words don't fill my plate.";
                Tell(ToQt(npc.GetInfo().name) + " doesn't want to help you.");
            }
            SaveAndRefresh();
        }
        else   // goodbye
        {
            if (didSomething)
                EndTurn({&player}, "You talked to " + ToQt(npc.GetInfo().name), 1);
            return;
        }
        didSomething = true;
    }
}

QString PlayPage::GetRumour()
{
    QStringList rumours;
    std::vector<POI*> secrets;
    for (const std::unique_ptr<POI>& place : campaign->GetMap().GetPois())
    {
        const QString where = ToQt(place->GetName());
        if (place->GetHiddenUntil() == HiddenUntil::EXPLORED && place->GetParent() == nullptr && !place->IsHinted())
            secrets.push_back(place.get());
        if (place->GetHiddenUntil() == HiddenUntil::ITEM)
        {
            const Item* item = campaign->GetItem(place->GetRevealItem());
            rumours.append("There are places that nobody can find any more. But if you ever see this, keep it: " + ToQt(item->GetName()) + ".");
        }
        if (place->IsHidden() || (place->GetParent() != nullptr && place->GetParent()->IsHidden()))
            continue;
        for (const Character* c : GetOpponents(*place))
            rumours.append("Stay away from " + where + ". Somebody saw " + ToQt(c->GetInfo().name) + " there, and lived to tell it.");
        if (!place->GetDrops().GetDrops().empty() && !IsHere())
            rumours.append("They say that something valuable lies in " + where + ". If you know where to look.");
        for (const NPC* npc : place->GetResidents())
        {
            const std::vector<Quest*>& given = npc->GetQuests();
            if (npc->IsAlive() && std::any_of(given.begin(), given.end(), [](const Quest* q) { return q->GetStatus() == QuestStatus::OPEN && q->IsAvailable(); }))
                rumours.append(ToQt(npc->GetInfo().name) + " in " + where + " is looking for people like you.");
        }
    }
    if (!secrets.empty() && (rumours.isEmpty() || Dice::RollDice(DiceTypes::D6) <= 4))
    {
        POI& secret = *secrets[Dice::RollDice(DiceTypes::D100) % secrets.size()];
        secret.SetHinted(true);
        return "Give me your map. Here" + (secret.GetBiome() != nullptr ? ", in " + ToQt(secret.GetBiome()->GetName()) : QString())
               + ". I don't know what it is, but I saw something. No road goes there.";
    }
    if (rumours.isEmpty())
        return "It has been quiet lately. Thanks to you, I hear!";
    return rumours[Dice::RollDice(DiceTypes::D100) % rumours.size()];
}

// ---- Shopping ----

std::vector<const Shop*> PlayPage::GetShops() const
{
    std::vector<const Shop*> shops;
    POI* place = SelectedPlace();
    if (place == nullptr)
        return shops;
    std::vector<POI*> around = campaign->GetMap().GetPlacesInside(place);
    around.insert(around.begin(), place);
    for (const POI* p : around)
    {
        if (p->GetKind() == POIKind::SHOP && !p->IsHidden() && GetOpponents(*p).empty())
            shops.push_back(static_cast<const Shop*>(p));
    }
    return shops;
}

void PlayPage::GoShopping()
{
    const std::vector<const Shop*> shops = GetShops();
    std::vector<Option> options;
    for (const Shop* s : shops)
        options.push_back({ToQt(s->GetName()), IconFor(*s)});
    if (shops.empty())
        return;
    const int choice = shops.size() == 1 ? 0 : AskChoice(this, "Shops", "Where do you want to go?", options);
    if (choice < 0)
        return;

    const Shop& shop = *shops[choice];
    Player& player = *GetParty()[current];
    group = GetPlayersWith(player);
    PlayerCharacter& character = *player.GetCharacter();
    bool didSomething = false;   // only looking around doesn't take your turn
    while (true)
    {
        const int todo = AskChoice(this, ToQt(shop.GetName()),
                                   ToQt(character.GetInfo().name) + " looks around. You have " + QString::number(campaign->GetGold()) + " gold together.",
                                   {{"Buy something", StandardIcon("coins")}, {"Sell something", StandardIcon("coins")}, {"Leave the shop", QIcon()}});
        if (todo == 0)
            didSomething = Buy(character, shop) || didSomething;
        else if (todo == 1)
            didSomething = Sell(character) || didSomething;
        else
            break;
    }
    if (didSomething)
        EndTurn({&player}, "You went shopping at " + ToQt(shop.GetName()), 1);
}

bool PlayPage::Buy(PlayerCharacter& buyer, const Shop& shop)
{
    bool bought = false;
    while (true)
    {
        std::vector<Option> options;
        for (const Ware& ware : shop.GetWares())
        {
            const Item& item = *campaign->GetItem(ware.item);
            // without the name, and for a potion only what it does
            const QString details = ToQt(item.GetSummary()).section('\n', item.GetType() == ItemType::CONSUMABLE ? 2 : 1).remove("- ");
            options.push_back({ToQt(item.GetName()) + ": " + QString::number(ware.price) + " gold" + (details.isEmpty() ? "" : "\n" + details), IconFor(item)});
        }
        options.push_back({"Back", QIcon()});
        const int choice = AskChoice(this, "Buy", shop.GetWares().empty() ? QString("The shelves are empty.")
                                                  : "You have " + QString::number(campaign->GetGold()) + " gold.", options);
        if (choice < 0 || choice >= static_cast<int>(shop.GetWares().size()))
            return bought;

        const Ware& ware = shop.GetWares()[choice];
        const Item& item = *campaign->GetItem(ware.item);
        if (ware.price > campaign->GetGold())
        {
            ShowMessage(this, "Too expensive", "You don't have enough gold for that.");
            continue;
        }
        campaign->AddGold(-ware.price);
        buyer.AddCopy(item);
        Tell(ToQt(buyer.GetInfo().name) + " buys: " + ToQt(item.GetName()) + " for " + QString::number(ware.price) + " gold.");
        bought = true;
        SaveAndRefresh();
    }
}

bool PlayPage::Sell(PlayerCharacter& seller)
{
    bool sold = false;
    while (true)
    {
        std::vector<ItemID> ids;
        for (const auto& [id, item] : seller.GetInventory().GetItems())
        {
            if (OfferFor(*item) > 0 && !seller.GetLoadout().IsEquipped(id) && !IsNeeded(*item))
                ids.push_back(id);
        }
        std::sort(ids.begin(), ids.end());
        std::vector<Option> options;
        for (ItemID id : ids)
        {
            const Item& item = *seller.GetInventory().GetItem(id);
            options.push_back({ToQt(item.GetName()) + ": " + QString::number(OfferFor(item)) + " gold", IconFor(item)});
        }
        options.push_back({"Back", QIcon()});
        const int choice = AskChoice(this, "Sell",
                                     ids.empty() ? "You have nothing to sell. Take something off first if you want to sell what you wear or hold."
                                                 : "The shop pays half of what a thing is worth.", options);
        if (choice < 0 || choice >= static_cast<int>(ids.size()))
            return sold;

        const Item& item = *seller.GetInventory().GetItem(ids[choice]);
        const int price = OfferFor(item);
        Tell(ToQt(seller.GetInfo().name) + " sells: " + ToQt(item.GetName()) + " for " + QString::number(price) + " gold.");
        campaign->AddGold(price);
        seller.RemoveItem(ids[choice]);
        sold = true;
        SaveAndRefresh();
    }
}

int PlayPage::OfferFor(const Item& item) const
{
    // Never more than half of what a shop asks for it, or the players could buy it cheap and sell it back for more
    int offer = SellPrice(item);
    for (const std::unique_ptr<POI>& place : campaign->GetMap().GetPois())
    {
        if (place->GetKind() != POIKind::SHOP)
            continue;
        for (const Ware& ware : static_cast<const Shop&>(*place).GetWares())
        {
            if (campaign->GetItem(ware.item)->GetName() == item.GetName())
                offer = std::min(offer, ware.price / 2);
        }
    }
    return offer;
}

bool PlayPage::IsNeeded(const Item& item) const
{
    // Like GetOwner: every character has its own copy, so the name tells which item it is
    auto isSame = [this, &item](ItemID id)
    {
        const Item* other = campaign->GetItem(id);
        return other != nullptr && other->GetName() == item.GetName();
    };
    const auto& quests = campaign->GetQuests();
    const auto& places = campaign->GetMap().GetPois();
    return std::any_of(quests.begin(), quests.end(), [&isSame](const std::unique_ptr<Quest>& q)
           { return q->GetGoal() == QuestGoal::OBTAIN_ITEM && q->GetStatus() != QuestStatus::COMPLETED && isSame(q->GetItem()); })
        || std::any_of(places.begin(), places.end(), [&isSame](const std::unique_ptr<POI>& p)
           { return p->GetHiddenUntil() == HiddenUntil::ITEM && isSame(p->GetRevealItem()); });
}

// ---- Crafting ----

std::vector<std::pair<PlayerCharacter*, ItemID>> PlayPage::FindMaterials(const std::string& name, const std::vector<PlayerCharacter*>& who) const
{
    std::vector<std::pair<PlayerCharacter*, ItemID>> found;
    for (PlayerCharacter* c : who)
    {
        for (const auto& [id, item] : c->GetInventory().GetItems())
        {
            // not what they wear or hold, and not what a quest or a hidden place still asks for
            if (item->GetName() == name && !c->GetLoadout().IsEquipped(id) && !IsNeeded(*item))
                found.push_back({c, id});
        }
    }
    return found;
}

void PlayPage::Craft()
{
    Player& player = *GetParty()[current];
    group = GetPlayersWith(player);
    PlayerCharacter& maker = *player.GetCharacter();
    bool made = false;   // only looking at the recipes doesn't take your turn
    while (true)
    {
        std::vector<Option> options;
        std::vector<bool> possible;
        for (const Recipe& recipe : campaign->GetRecipes())
        {
            const Item& result = *campaign->GetItem(recipe.result);
            QStringList needs;
            bool enough = true;
            for (const Ingredient& i : recipe.ingredients)
            {
                const std::string& name = campaign->GetItem(i.item)->GetName();
                const int have = static_cast<int>(FindMaterials(name, GetGroup()).size());
                enough = enough && have >= i.amount;
                needs.append(ToQt(name) + " " + QString::number(have) + "/" + QString::number(i.amount));
            }
            possible.push_back(enough);
            options.push_back({ToQt(result.GetName()) + (enough ? "" : " (materials missing)") + "\n" + needs.join(", "), IconFor(result)});
        }
        options.push_back({"Done", QIcon()});
        const int choice = AskChoice(this, "Crafting", "What do you want to make? The materials come out of the bags of everybody who is here.", options);
        if (choice < 0 || choice >= static_cast<int>(possible.size()))
            break;
        if (!possible[choice])
        {
            ShowMessage(this, "Not enough materials", "Find or buy the missing materials first.");
            continue;
        }

        const Recipe& recipe = campaign->GetRecipes()[choice];
        for (const Ingredient& i : recipe.ingredients)
        {
            const auto found = FindMaterials(campaign->GetItem(i.item)->GetName(), GetGroup());
            for (int n = 0; n < i.amount; n++)
                found[n].first->RemoveItem(found[n].second);
        }
        const Item& result = *campaign->GetItem(recipe.result);
        maker.AddCopy(result);
        Tell(ToQt(maker.GetInfo().name) + " makes: " + ToQt(result.GetName()) + ".");
        made = true;
        SaveAndRefresh();
    }
    if (made)
        EndTurn({&player}, "You did some crafting", 1);
}

// ---- Travelling and resting ----

std::optional<Route> PlayPage::ChooseRoute(const std::vector<Player*>& who, const POI* place, Coordinate to)
{
    const std::vector<Route> routes = FindRoutes(campaign->GetMap(), who.front()->GetPosition(), to);
    const bool isNight = PartOfDayAt(HoursOf(*who.front())) == PartOfDay::NIGHT;
    while (routes.size() > 1)
    {
        std::vector<Option> options;
        for (const Route& r : routes)
        {
            const int hours = std::max(1, qRound(r.hours));
            const QString danger = r.danger < 0.02 ? "safe" : r.danger < 0.3 ? "a bit of danger" : r.danger < 0.7 ? "dangerous" : "very dangerous";
            const int toll = r.toll * static_cast<int>(who.size());
            const bool isPartlyWild = r.best != Way::WILDERNESS
                                      && std::any_of(r.steps.begin(), r.steps.end(), [](const Route::Step& s) { return s.way == Way::WILDERNESS; });
            options.push_back({ToQt(ToString(r.best)) + (isPartlyWild ? " and wilderness: " : ": ")
                               + QString::number(hours) + (hours == 1 ? " hour, " : " hours, ") + danger
                               + (toll > 0 ? ", " + QString::number(toll) + " gold toll" : ", free"),
                               StandardIcon(r.best == Way::MAIN_ROAD ? "coins" : r.best == Way::DIRT_PATH ? "map" : "camp")});
        }
        const int choice = AskChoice(this, "How do you get to " + (place != nullptr ? ToQt(place->GetName()) : QString("that spot")) + "?",
                                     QString("The main road is safe, but you pay toll. A dirt path is free. In the wilderness you go slowly and it is "
                                             "dangerous, but only there you find what is on no map.")
                                     + (isNight ? "\nIt is night: everything outside the main road is more dangerous now." : "")
                                     + "\nYou have " + QString::number(campaign->GetGold()) + " gold.", options);
        if (choice < 0)
            return std::nullopt;
        const Route& route = routes[choice];
        const int toll = route.toll * static_cast<int>(who.size());
        if (toll <= campaign->GetGold())
        {
            campaign->AddGold(-toll);
            return route;
        }
        ShowMessage(this, "Halt!", "The guard of the toll house shakes his head. \"No gold, no road.\"");
    }
    return routes.front();   // there are no roads, so nothing to choose
}

void PlayPage::Travel(const std::vector<Player*>& who, POI* place, Coordinate to)
{
    group = who;
    const std::optional<Route> route = ChooseRoute(who, place, to);
    if (!route)
        return;

    const int duration = std::max(1, qRound(route->hours));
    const int begin = HoursOf(*who.front());   // the others may have been busy for longer
    const std::vector<Player*> party = GetParty();
    const QString way = route->best == Way::MAIN_ROAD ? " over the main road" : route->best == Way::DIRT_PATH ? " over a dirt path" : " through the wilderness";
    Tell((who.size() == party.size() ? QString("You travel") : NamesOf(who) + (who.size() > 1 ? " travel" : " travels"))
         + " for " + QString::number(duration) + (duration == 1 ? " hour" : " hours") + way
         + (place != nullptr ? " to " + ToQt(place->GetName()) : "") + "."
         + (route->toll > 0 ? " The toll is " + QString::number(route->toll * who.size()) + " gold." : ""));

    Refresh();
    std::vector<MapView::Traveller> travellers;
    for (const Player* p : party)
    {
        const bool isWalking = std::find(who.begin(), who.end(), p) != who.end();
        travellers.push_back({PortraitFor(*p->GetCharacter(), 68), p->GetPosition(), p->GetPlace(), false, isWalking});
    }
    map->OpenPlace(nullptr);
    map->SetTravellers(travellers);

    // Something can happen on every part of the way, but never on a main road
    std::vector<Coordinate> points = {who.front()->GetPosition()};
    std::vector<std::size_t> risky;   // positions in points
    for (const Route::Step& step : route->steps)
    {
        points.push_back(step.to);
        if (step.way != Way::MAIN_ROAD)
            risky.push_back(points.size() - 1);
    }
    const double danger = 1 - std::exp(-route->danger * (PartOfDayAt(begin) == PartOfDay::NIGHT ? 1.5 : 1));
    if (!risky.empty() && Dice::RollDice(DiceTypes::D100) <= 100 * danger)
    {
        const std::size_t half = risky[Dice::RollDice(DiceTypes::D100) % risky.size()];
        const int halfway = begin + static_cast<int>(duration * half / (points.size() - 1));
        map->Walk({points.begin(), points.begin() + half + 1}, begin, halfway);
        MeetSomething(campaign->GetMap().GetBiomeAt(points[half]));
        if (hasLost)   // the campaign was opened again, so the players are back where they were
            return;
        map->OpenPlace(nullptr);
        map->SetTravellers(travellers);
        map->Walk({points.begin() + half, points.end()}, halfway, begin + duration);
    }
    else
        map->Walk(points, begin, begin + duration);

    LookAround(*route);
    if (place == nullptr)
    {
        // Maybe they went to look at something that wasn't on their map
        for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
        {
            if (p->GetParent() == nullptr && !p->IsHidden() && Distance(p->GetCoordinates(), to) <= FIND_DISTANCE)
                place = p.get();
        }
        if (place != nullptr)
            to = place->GetCoordinates();
    }
    for (std::size_t i = 0; i < party.size(); i++)
    {
        if (std::find(who.begin(), who.end(), party[i]) == who.end())
            continue;
        party[i]->MoveTo(to, place);
        spent[i] += duration;
        if (party[i] == campaign->GetLeader())
            campaign->SetPartyPosition(to);
    }
    campaign->PassTime(std::max(0, begin + duration - campaign->GetHours()));
    selectedPlace = PlaceIndex(place);
    selectedSpot = to;
    ReadPlace(place, to);
}

void PlayPage::ReadPlace(const POI* place, Coordinate position)
{
    const Biome* biome = campaign->GetMap().GetBiomeAt(position);
    described.insert(place);
    page.append(ToQt(LookOf(place, biome)));
    page.append(ToQt(AmbientText(place, biome, campaign->GetHours(), campaign->GetHours())));
    const QString who = WhoIsIn(place);
    if (!who.isEmpty())
        page.append(who);
    ShowPage(place != nullptr ? ToQt(place->GetName()) : biome != nullptr ? ToQt(biome->GetName()) : QString("Open land"),
             (place != nullptr ? IconFor(*place) : StandardIcon("map")).pixmap(120, 120));
}

QString PlayPage::WhoIsIn(const POI* place) const
{
    if (place == nullptr)
        return "";
    if (!GetOpponents(*place).empty())
        return "Somebody here wants to fight you! ";
    QStringList names;
    for (const NPC* npc : place->GetResidents())
    {
        if (npc->IsAlive())
            names.append(ToQt(npc->GetInfo().name + " (" + npc->GetRole() + ")"));
    }
    return names.isEmpty() ? "" : "You see " + names.join(", ") + ". ";
}

// ---- Hidden places ----

void PlayPage::Discover(POI& place)
{
    place.Reveal();
    Tell("You discovered " + ToQt(place.GetName()) + "! It is on your map now.");
    GiveXp(XpForPart(DISCOVERY_XP), GetGroup());
}

void PlayPage::Hint(POI& place)
{
    if (place.IsHinted())
        return;
    place.SetHinted(true);
    Tell("Far from the road you see something that is not on your map. You draw a question mark there.");
}

void PlayPage::LookAround(const Route& route)
{
    for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
    {
        if (p->GetHiddenUntil() != HiddenUntil::EXPLORED || p->GetParent() != nullptr)
            continue;
        double nearest = SEE_DISTANCE + 1;
        for (const Route::Step& step : route.steps)
        {
            // From the main road you never get close enough to see what it is
            const double distance = Distance(step.to, p->GetCoordinates());
            nearest = std::min(nearest, step.way == Way::MAIN_ROAD ? std::max(distance, FIND_DISTANCE + 1) : distance);
        }
        if (nearest <= FIND_DISTANCE)
            Discover(*p);
        else if (nearest <= SEE_DISTANCE)
            Hint(*p);
    }
}

void PlayPage::RevealPlaces()
{
    QString html;
    for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
    {
        ItemID id = 0;
        const Quest* quest = p->GetRevealQuest();
        const bool isGiven = quest != nullptr && (quest->GetStatus() != QuestStatus::OPEN || quest == campaign->GetMainQuest());
        const bool hasMap = p->GetHiddenUntil() == HiddenUntil::ITEM && GetOwner(p->GetRevealItem(), id, GetPlayers()) != nullptr;
        const std::vector<Player*> party = GetParty();
        const bool isThere = p->IsHidden() && std::any_of(party.begin(), party.end(), [&](const Player* player) { return player->GetPlace() == p.get(); });
        if (!isGiven && !hasMap && !isThere)
            continue;
        p->Reveal();
        if (isThere)   // the start of the campaign
            continue;
        const POI* outer = p->GetParent();
        const QString where = outer != nullptr ? ToQt(outer->GetName()) : p->GetBiome() != nullptr ? ToQt(p->GetBiome()->GetName()) : QString("the open land");
        Log("New on your map: " + ToQt(p->GetName()) + ".");
        html += "<b>" + ToQt(p->GetName()).toHtmlEscaped() + "</b>, in " + where.toHtmlEscaped() + "<br>";
    }
    if (html.isEmpty())
        return;
    Refresh();
    ReadOut(this, "New on your map", "Now you know where to look:<br><br>" + html, StandardIcon("map").pixmap(120, 120));
}

void PlayPage::MeetSomething(const Biome* biome)
{
    if (Dice::RollDice(DiceTypes::D6) <= 2)
    {
        MeetWanderers(biome);
        return;
    }

    const TravelEvent event = PickTravelEvent(biome, campaign->GetTravelEvents());
    const std::optional<SkillRoll> roll = RollSkill(this, ToQt(event.title), ToQt(event.story), event.skill, event.needed,
                                                    GetGroup(), campaign->GetRuleset(), false);
    const QString text = ToQt(roll->success ? event.successText : event.failureText);
    QString effect;
    switch (roll->success ? event.success : event.failure)
    {
    case TravelResult::NOTHING:
        break;
    case TravelResult::HURT:
        HurtGroup();
        effect = "Everybody loses a bit of health.";
        break;
    case TravelResult::HEAL:
        for (PlayerCharacter* c : GetGroup())
            c->Heal(Dice::RollDice(DiceTypes::D6) + 1);
        effect = "Everybody gets a bit of health back.";
        break;
    case TravelResult::INSPIRATION:
        roll->who->SetInspiration(true);
        effect = ToQt(roll->who->GetInfo().name) + " is inspired.";
        break;
    }
    Tell(text + (effect.isEmpty() ? "" : " " + effect));
    ShowPage(ToQt(event.title), StandardIcon("map").pixmap(110, 110));
    Refresh();
}

void PlayPage::MeetWanderers(const Biome* biome)
{
    const std::vector<PlayerCharacter*> all = GetGroup();
    int level = 1;
    for (const PlayerCharacter* c : all)
        level = std::max(level, c->GetLevel());
    const std::vector<std::unique_ptr<Enemy>> wanderers = MakeWanderers(biome, static_cast<int>(all.size()), level, campaign->GetRuleset());
    std::vector<Character*> opponents;
    for (const std::unique_ptr<Enemy>& enemy : wanderers)
        opponents.push_back(enemy.get());

    const std::optional<SkillRoll> roll = RollSkill(this, "Something moves", "The birds stop singing. You are not alone here.", Skill::SURVIVAL, 12,
                                                    all, campaign->GetRuleset(), false);
    const QString who = ToQt(roll->who->GetInfo().name);
    Tell(roll->success ? who + " hears them in time. Weapons out!" : "Nobody hears them coming. An ambush!");
    ShowPage("Something moves", StandardIcon("weapon").pixmap(110, 110));
    FightAgainst(opponents, biome, roll->success ? Surprise::NOBODY : Surprise::PLAYERS);
    ShowPage("After the fight", StandardIcon("weapon").pixmap(110, 110));
}

void PlayPage::HurtGroup()
{
    for (PlayerCharacter* c : GetGroup())
        c->SetHealth(std::max(1, c->GetHealth() - Dice::RollDice(DiceTypes::D4)));
}

void PlayPage::GiveXp(int xp, const std::vector<PlayerCharacter*>& to)
{
    Tell((to.size() == GetPlayers().size() ? "Everybody gets " : "Everybody here gets ") + QString::number(xp) + " XP.");
    const std::vector<int> before = GetLevels();
    for (PlayerCharacter* c : to)
    {
        c->GainXP(xp);
        while (c->LevelUp(campaign->GetRuleset()))
        {
        }
    }
    CelebrateLevels(before);
}

std::vector<int> PlayPage::GetLevels() const
{
    std::vector<int> levels;
    for (const PlayerCharacter* c : GetPlayers())
        levels.push_back(c->GetLevel());
    return levels;
}

void PlayPage::CelebrateLevels(const std::vector<int>& before)
{
    const std::vector<PlayerCharacter*> all = GetPlayers();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        if (all[i]->GetLevel() == before[i])
            continue;
        const QString name = ToQt(all[i]->GetInfo().name);
        const QString level = QString::number(all[i]->GetLevel());
        QString text = name + " is stronger now, with " + QString::number(all[i]->GetMaxHealth()) + " hit points.";
        for (const Ability& a : ClassAbilities(all[i]->GetCharacterClass(), all[i]->GetLevel()))
        {
            if (a.level > before[i])
                text += "\n\nNew ability: " + ToQt(a.name) + ". " + ToQt(a.description);
        }
        const int points = (all[i]->GetLevel() - before[i]) * campaign->GetPointsPerLevel();
        if (points > 0)
        {
            all[i]->SetStatPoints(all[i]->GetStatPoints() + points);
            text += "\n\nStat points to spend: " + QString::number(all[i]->GetStatPoints()) + ". Click the character to use them.";
        }
        Log(name + " is now level " + level + "!");
        ShowMessage(this, "Level " + level + "!", text, PortraitFor(*all[i], 140));
    }
}

void PlayPage::Rest()
{
    Player& player = *GetParty()[current];
    const int hours = HoursUntilMorning(HoursOf(player));
    Sleep({&player});
    if (hasLost)
        StartRound();
    else
        EndTurn({&player}, "Good night", hours);
}

void PlayPage::RestTogether()
{
    std::vector<Player*> awake = GetParty();
    while (!awake.empty())
    {
        const std::vector<Player*> together = GetPlayersWith(*awake.front());
        Sleep(together);
        if (hasLost)
        {
            StartRound();
            return;
        }
        for (const Player* p : together)
            awake.erase(std::find(awake.begin(), awake.end(), p));
    }
    const std::vector<Player*> party = GetParty();
    for (std::size_t i = 0; i < party.size(); i++)
        spent[i] += HoursUntilMorning(HoursOf(*party[i]));
    ShowPage("Good night", StandardIcon("camp").pixmap(120, 120));
    EndRound();
}

void PlayPage::Sleep(const std::vector<Player*>& who)
{
    const POI* place = who.front()->GetPlace();
    const bool isSafe = place != nullptr && place->IsSafeToRest();
    if (!isSafe)
    {
        // In the open somebody has to stay awake, and sometimes that isn't for nothing
        const Biome* biome = campaign->GetMap().GetBiomeAt(who.front()->GetPosition());
        const double danger = 0.1 + (biome != nullptr ? biome->EncounterChance() : 0.1);
        if (Dice::RollDice(DiceTypes::D100) <= 100 * danger)
        {
            group = GetPlayersWith(*who.front());   // everybody who is there wakes up from it
            Tell("Something wakes you up in the middle of the night.");
            MeetWanderers(biome);
            if (hasLost)
                return;
        }
    }
    for (const Player* p : who)
    {
        PlayerCharacter* c = p->GetCharacter();
        c->Rest();
        for (auto i = searched.begin(); i != searched.end();)
            i = i->first == c ? searched.erase(i) : std::next(i);
        for (auto i = asked.begin(); i != asked.end();)
            i = i->first == c ? asked.erase(i) : std::next(i);
        for (auto i = failedQuestions.begin(); i != failedQuestions.end();)
            i = std::get<0>(*i) == c ? failedQuestions.erase(i) : std::next(i);
    }
    Tell(NamesOf(who) + (who.size() > 1 ? " sleep" : " sleeps") + (place != nullptr ? " in " + PlaceName(*who.front()) : QString(" under the stars"))
         + " until the sun comes up. Full health again, and all abilities are ready.");
    if (isSafe)
        Tell("At breakfast somebody says: \"" + GetRumour() + "\"");
}

void PlayPage::OpenCharacter(int row)
{
    // You can only give something to who stands next to you
    Player& player = *GetParty()[row];
    std::vector<Player*> others = GetPlayersWith(player);
    others.erase(std::find(others.begin(), others.end(), &player));

    CharacterDialog(*player.GetCharacter(), CharactersOf(others), campaign->GetRuleset(), this).exec();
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

    if (!Confirm(this, quest.GetGoal() == QuestGoal::PLAYERS_DECIDE ? "Did you complete this quest?"
                                                                    : "You didn't finish this quest yet. Complete it anyway?"))
        return;
    Complete(quest);
    SaveAndRefresh();
}

void PlayPage::FinishQuests()
{
    for (Quest* q : GetShownQuests())
    {
        const std::vector<const Character*>& targets = q->GetTargets();
        ItemID id = 0;
        if ((!targets.empty() && std::none_of(targets.begin(), targets.end(), [](const Character* c) { return c->IsAlive(); }))
            || (q->GetGoal() == QuestGoal::OBTAIN_ITEM && GetOwner(q->GetItem(), id, GetPlayers()) != nullptr))
            ReachGoal(*q);
    }
}

void PlayPage::ReachGoal(Quest& quest)
{
    if (quest.GetStatus() == QuestStatus::RETURNING || quest.GetStatus() == QuestStatus::COMPLETED)
        return;

    const NPC* giver = GetGiver(quest);
    if (!quest.MustReturn() || giver == nullptr)   // without a giver the quest could never end
    {
        Complete(quest);
        return;
    }
    quest.SetStatus(QuestStatus::RETURNING);
    ShowMessage(this, "You did it!", "You did what the quest \"" + ToQt(quest.GetTitle())
                                                        + "\" asked. Go back to " + ToQt(giver->GetInfo().name) + " and talk.");
}

void PlayPage::HandIn(Quest& quest)
{
    if (quest.GetGoal() == QuestGoal::OBTAIN_ITEM)
    {
        const QString item = ToQt(campaign->GetItem(quest.GetItem())->GetName());
        ItemID id = 0;
        PlayerCharacter* owner = GetOwner(quest.GetItem(), id, GetGroup());
        if (owner == nullptr)   // used, thrown away, or somebody has it who is somewhere else
        {
            ShowMessage(this, "Where is it?", "Nobody here has this: " + item);
            return;
        }
        owner->RemoveItem(id);
        ShowMessage(this, "You hand it over", item);
    }
    Complete(quest);
}

const NPC* PlayPage::GetGiver(const Quest& quest) const
{
    // Only somebody who lives in a place, because the players have to be able to go there
    for (const std::unique_ptr<POI>& place : campaign->GetMap().GetPois())
    {
        for (const NPC* npc : place->GetResidents())
        {
            const std::vector<Quest*>& given = npc->GetQuests();
            if (npc->IsAlive() && npc->GetAttitude() != CharacterAttitude::HOSTILE
                && std::find(given.begin(), given.end(), &quest) != given.end())
                return npc;
        }
    }
    return nullptr;
}

PlayerCharacter* PlayPage::GetOwner(ItemID item, ItemID& id, const std::vector<PlayerCharacter*>& characters) const
{
    // Every character has copies with their own ID, so the name tells if it is the right item
    const std::string& name = campaign->GetItem(item)->GetName();
    for (PlayerCharacter* c : characters)
    {
        for (const auto& [itemId, own] : c->GetInventory().GetItems())
        {
            if (own->GetName() == name)
            {
                id = itemId;
                return c;
            }
        }
    }
    return nullptr;
}

QString PlayPage::GoalText(const Quest& quest) const
{
    if (quest.GetStatus() == QuestStatus::COMPLETED)
        return "";
    if (quest.GetStatus() == QuestStatus::RETURNING)
    {
        const NPC* giver = GetGiver(quest);
        return giver != nullptr ? "\nGoal: go back to " + ToQt(giver->GetInfo().name) : "";
    }

    switch (quest.GetGoal())
    {
    case QuestGoal::PLAYERS_DECIDE:
        break;
    case QuestGoal::DEFEAT:
    {
        const std::vector<const Character*>& targets = quest.GetTargets();
        if (targets.size() == 1)
            return "\nGoal: defeat " + ToQt(targets.front()->GetInfo().name);
        const auto defeated = std::count_if(targets.begin(), targets.end(), [](const Character* c) { return !c->IsAlive(); });
        if (!targets.empty())
            return "\nGoal: " + QString::number(defeated) + " of " + QString::number(targets.size()) + " enemies defeated";
        break;
    }
    case QuestGoal::OBTAIN_ITEM:
        return "\nGoal: obtain " + ToQt(campaign->GetItem(quest.GetItem())->GetName());
    case QuestGoal::SEARCH_PLACE:
        return "\nGoal: search " + ToQt(quest.GetPlace()->GetName());
    }
    return "";
}

void PlayPage::Complete(Quest& quest)
{
    const bool isMain = &quest == campaign->GetMainQuest();
    quest.SetStatus(QuestStatus::COMPLETED);
    const QStringList before = page;   // that is still going on, it gets its own page later
    page.clear();
    const int gold = isMain ? MAIN_QUEST_GOLD : QUEST_GOLD;
    campaign->AddGold(gold);
    Tell("Quest completed: " + ToQt(quest.GetTitle()) + ". Your reward is " + QString::number(gold) + " gold.");
    GiveXp(XpForPart(isMain ? MAIN_QUEST_XP : quest.StartsByItself() ? STORY_XP : QUEST_XP), GetPlayers());
    if (!quest.GetEnding().empty())
        page.prepend(ToQt(quest.GetEnding()));
    if (isMain)
        page.append("This was the main quest, so you finished the campaign! You can keep playing if you want.");
    ShowPage(isMain ? "You did it, together!" : "Quest completed", StandardIcon("crown").pixmap(120, 120));
    page = before;
    StartNextQuests();
}

void PlayPage::StartNextQuests()
{
    for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
    {
        if (q->GetStatus() != QuestStatus::OPEN || !q->StartsByItself() || !q->IsAvailable() || q.get() == campaign->GetMainQuest())
            continue;
        q->SetStatus(QuestStatus::ACTIVE);
        Log("New quest: " + ToQt(q->GetTitle()) + ".");
        ReadOut(this, ToQt(q->GetTitle()), ToQt(q->GetDescription()).toHtmlEscaped().replace("\n", "<br>") + GoalText(*q).toHtmlEscaped().replace("\n", "<br><br>"),
                StandardIcon("scroll").pixmap(120, 120));
    }
}

int PlayPage::XpForPart(double part) const
{
    int level = 1;
    for (const int l : GetLevels())
        level = std::max(level, l);
    const Ruleset& rules = campaign->GetRuleset();
    level = std::min(level, rules.MaxLevel() - 1);
    return qRound(part * (rules.XpForLevel(level + 1) - rules.XpForLevel(level)) / 5) * 5;
}

} // namespace cforge
