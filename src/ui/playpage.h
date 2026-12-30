#ifndef PLAYPAGE_H
#define PLAYPAGE_H

#include <QPixmap>
#include <QStringList>
#include <QWidget>
#include <memory>
#include <optional>
#include <set>
#include <tuple>
#include <vector>

#include "world/shop.h"
#include <utility>
#include <vector>

#include "inventory/droptable.h"
#include "inventory/item.h"
#include "world/area.h"

class QLabel;
class QListWidget;
class QHBoxLayout;
class QPushButton;
class QTextBrowser;

namespace cforge
{

class Biome;
class Campaign;
class Character;
class NPC;
class Player;
class PlayerCharacter;
class POI;
class Quest;
class PartyView;
class MapView;
enum class Surprise;
struct Route;

// The screen where a campaign is played: the players, their quests and the places in the world. The
// players stand somewhere on the map and have to travel to a place before they can do something there.
// Everything that happens is saved right away, so there is no save button.
//
// It is played in rounds. First the group talks, and the game leader decides where everybody goes: together
// or split up. Then every player gets a turn, in order, and does one thing in the place where they are.
class PlayPage : public QWidget
{
    Q_OBJECT

public:
    explicit PlayPage(QWidget* parent = nullptr);
    ~PlayPage() override;   // in the cpp: the unique_ptr needs the full Campaign type

    void OpenCampaign(const QString& path);   // throws std::runtime_error if the file can't be read
    void StartCampaign();   // the first time: the prologue, choosing a leader, and the first round
    void StartRound();      // the group talks about what to do next

signals:
    void BackClicked();

private:
    void ShowPrologue();   // does nothing if the campaign has none

    // The rounds
    enum class Stage { PLANNING, TURNS };
    void ChooseLeader();
    void SplitUp();
    void SendEverybody();                 // to what is selected on the map
    void Send(const std::vector<Player*>& who, POI* place, Coordinate position);   // who isn't there yet goes there
    void Travel(const std::vector<Player*>& who, POI* place, Coordinate to);       // over the map of the world
    // Main road, dirt path or straight through the wilderness. Pays the toll. Nothing = they stay where they are.
    std::optional<Route> ChooseRoute(const std::vector<Player*>& who, const POI* place, Coordinate to);
    void ReadPlace(const POI* place, Coordinate position);   // the page with what they see when they get there
    QString WhoIsIn(const POI* place) const;

    // Hidden places
    void RevealPlaces();                 // looks which quests were accepted and which maps were found
    void Discover(POI& place);           // found by exploring, that is worth something
    void Hint(POI& place);               // a question mark on the map
    void LookAround(const Route& route); // what the players see next to the road
    void StartTurns();
    void NextTurn();                      // ends the round after the last one
    void AskTurn();                       // what does this player do?
    void EndTurn(const std::vector<Player*>& who, const QString& title, int hours);   // for all of them, then the next turn
    void EndRound();
    QStringList GetTopics() const;        // to talk about at the start of a round

    std::vector<Player*> GetParty() const;                     // every player with a character
    std::vector<Player*> GetPlayersWith(const Player& player) const;   // in the same place, with the player too
    std::vector<PlayerCharacter*> GetGroup() const;            // the characters of 'group'
    QString DeciderName() const;                               // the leader, or the first of the group without one
    QString PlaceName(const Player& player) const;
    bool IsSelected(const Player& player) const;               // is this player at what is selected?
    int HoursOf(const Player& player) const;                   // the time for this player, during a round

    void Refresh();      // shows the campaign as it is now
    void ShowPlace();    // the details of the selected place
    void SaveAndRefresh();

    void ShowFaces(bool isHere);     // who is in the selected place, click to talk
    QString Greeting(const NPC& npc) const;
    std::vector<int> GetLevels() const;                       // of every player
    void CelebrateLevels(const std::vector<int>& before);     // tells who went up since then
    void Log(const QString& text);    // adds it to the story next to the map
    void Tell(const QString& text);   // also puts it on the next page that is read out loud
    void ShowPage(const QString& title, const QPixmap& picture);   // everything that was told since the last page

    // What the players can do where they are
    void Fight();
    void Search();
    void SolvePuzzle();                  // everybody who is there thinks along
    void TalkToSomeone();
    // The selected place if it is a shop, and the shops inside it
    std::vector<const Shop*> GetShops() const;
    void GoShopping();
    void Craft();
    // The bags and item numbers of the materials with this name that these characters can use up
    std::vector<std::pair<PlayerCharacter*, ItemID>> FindMaterials(const std::string& name, const std::vector<PlayerCharacter*>& who) const;
    bool Buy(PlayerCharacter& buyer, const Shop& shop);   // true if something was bought
    bool Sell(PlayerCharacter& seller);                // true if something was sold
    int OfferFor(const Item& item) const;              // what a shop pays for it
    bool IsNeeded(const Item& item) const;             // a quest or a hidden place asks for it
    void TalkTo(const NPC& npc);
    void Rest();
    void RestTogether();                 // everybody, instead of taking turns
    void Sleep(const std::vector<Player*>& who);   // they are all in the same place

    void MeetSomething(const Biome* biome);    // on the way
    void MeetWanderers(const Biome* biome);
    enum class Result { WON, LOST, RAN_AWAY };
    Result FightAgainst(const std::vector<Character*>& opponents, const Biome* scenery, Surprise surprise);
    void HurtGroup();                    // but nobody goes down from it
    void GiveXp(int xp, const std::vector<PlayerCharacter*>& to);   // with new levels
    int DifficultyHere() const;          // for skill checks
    QString GetRumour();                 // about something that the players didn't do yet, or a hint

    void OpenCharacter(int row);
    void CompleteQuest();
    void FinishQuests();   // looks if the goal of a quest is reached
    void ReachGoal(Quest& quest);   // completes it, or sends the players back to who gave it
    void HandIn(Quest& quest);      // the players are back
    void Complete(Quest& quest);
    void StartNextQuests();         // the ones that start by themselves after what was completed
    int XpForPart(double part) const;   // of what the strongest player needs for a new level
    QString GoalText(const Quest& quest) const;
    const NPC* GetGiver(const Quest& quest) const;                      // nullptr = nobody (any more)
    // Who of them has this item of the campaign, 'id' becomes the number of their copy. nullptr = nobody
    PlayerCharacter* GetOwner(ItemID item, ItemID& id, const std::vector<PlayerCharacter*>& characters) const;

    void CollectDrops(POI& place);           // of everybody who was defeated there
    DropTable TakeLoot(const DropTable& drops);   // rolls the drops, the group divides them. Returns what they left
    std::vector<PlayerCharacter*> GetPlayers() const;
    POI* SelectedPlace() const;              // null if it is a spot in the wild
    Coordinate SelectedPosition() const;     // on the map of the world
    bool IsHere() const;                     // is who has the turn at what is selected? While planning: anybody
    const Biome* SelectedBiome() const;      // nullptr = open land
    POI* OpenPlace() const;                  // null = the players look at the world
    int PlaceIndex(const POI* place) const;  // -1 if there is no place
    void SelectPlace(const POI* place);      // also shows the map that it lies on
    void Enter();
    void Leave();
    std::vector<Character*> GetOpponents(const POI& place) const;   // everyone there who wants to fight
    std::vector<Quest*> GetShownQuests() const;                     // the main quest and the accepted ones

    std::unique_ptr<Campaign> campaign;
    QString path;

    QLabel* title = nullptr;
    PartyView* players = nullptr;
    QTextBrowser* story = nullptr;      // what happened since this campaign was opened
    QListWidget* quests = nullptr;
    MapView* map = nullptr;
    int selectedPlace = 0;   // position in the list of places of the map, -1 = a spot in the wild
    Coordinate selectedSpot;   // that spot

    // Until their next rest: who already searched where, and who already asked whom for help
    std::set<std::pair<const PlayerCharacter*, const POI*>> searched;
    std::set<std::pair<const PlayerCharacter*, const NPC*>> asked;
    std::set<std::tuple<const PlayerCharacter*, const NPC*, int>> failedQuestions;   // the int is the number of the topic
    std::set<std::pair<const NPC*, int>> wonQuestions;   // answered after a roll, so no new roll

    // This round. The numbers are positions in GetParty().
    Stage stage = Stage::PLANNING;
    int current = 0;                 // who has the turn
    int turnNumber = 0;              // goes up with every turn
    std::vector<bool> isDone;        // who had a turn
    std::vector<int> spent;          // how many hours everybody was busy, the round lasts as long as the longest
    int roundStart = 0;              // in hours
    std::vector<Player*> group;      // who is doing something now, for example everybody in the same fight
    bool hasLost = false;            // a fight, so the campaign was opened again and the round is over
    QStringList page;                // what the next page tells
    QStringList lastRound;           // everything that was told in it
    std::set<const POI*> described;  // places that were already read out in this round
    int openPlace = -1;      // the place whose inside is on the map, -1 = the world
    QLabel* clock = nullptr;         // the day and the weather
    QString toldTime;                // the last heading in the story
    QLabel* placeName = nullptr;
    QHBoxLayout* faces = nullptr;
    QLabel* placeIcon = nullptr;
    QTextBrowser* placeDetails = nullptr;
    QLabel* turnSign = nullptr;           // who has to do something now
    QPushButton* travelButton = nullptr;
    QPushButton* splitButton = nullptr;
    QPushButton* restTogetherButton = nullptr;
    QPushButton* startTurnsButton = nullptr;
    QPushButton* leaderButton = nullptr;
    QPushButton* waitButton = nullptr;
    QPushButton* endRoundButton = nullptr;
    QPushButton* enterButton = nullptr;   // to the map inside the selected place
    QPushButton* leaveButton = nullptr;
    QPushButton* prologueButton = nullptr;
    QPushButton* fightButton = nullptr;
    QPushButton* searchButton = nullptr;
    QPushButton* puzzleButton = nullptr;
    QPushButton* talkButton = nullptr;
    QPushButton* shopButton = nullptr;
    QPushButton* craftButton = nullptr;
    QPushButton* restButton = nullptr;
};

} // namespace cforge

#endif // PLAYPAGE_H
