#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <QObject>
#include <memory>
#include <optional>
#include <vector>

#include "world/map.h"
#include "campaign/player.h"
#include "mechanics/ruleset/ruleset.h"
#include "character/characterfactory.h"
#include "character/enemygroup.h"
#include "content/travelevents.h"
#include "campaign/recipe.h"
#include "inventory/item.h"

namespace cforge
{

class Quest;

// How players get the six stats of a new character. The creator of the campaign decides.
enum class StatMethod
{
    ROLL,        // 4d6, drop the lowest die
    POINT_BUY,   // divide 27 points
    MANUAL       // type them in
};

inline std::string ToString(StatMethod value)
{
    switch (value)
    {
    case StatMethod::ROLL: return "Roll dice";
    case StatMethod::POINT_BUY: return "Divide points";
    case StatMethod::MANUAL: return "Type in";
    }
    return "Unknown";
}

class Campaign : public QObject
{
    Q_OBJECT
public:
    explicit Campaign(QObject *parent = nullptr);
    ~Campaign();   // defined in the cpp so Quest can stay forward declared here

    //name and description
    // Vereiste 32: useful getters and setters for member variables
    // name is private. GetName() leest ze en SetName() is de enige manier om ze te wijzigen, en die
    // weigert een lege naam omdat een campaign zonder naam niet bewaard of gekozen kan worden.
    // Vereiste 39: at least 4 useful const references for functions
    // De naam wordt teruggegeven zonder de string te kopieren, en de aanroeper kan ze via deze
    // referentie niet wijzigen.
    const std::string& GetName() const;
    // Vereiste 39: at least 4 useful const references for functions
    // De nieuwe naam wordt niet gekopieerd bij de aanroep en de functie kan het origineel niet
    // aanpassen.
    void SetName(const std::string& newName);   // must not be empty
    const std::string& GetDescription() const;
    void SetDescription(const std::string& text);

    // The story before the campaign starts: a text, and a video that is a link or "uploads/<file>".
    // Both can be empty.
    const std::string& GetPrologue() const;
    void SetPrologue(const std::string& text);
    const std::string& GetPrologueVideo() const;
    void SetPrologueVideo(const std::string& video);

    // In a custom campaign the editor also lets you make your own items and enemies
    bool IsCustom() const;
    void SetCustom(bool custom);

    //map
    Map& GetMap();
    const Map& GetMap() const;
    // Where the players are on the map of the world, also in the wild. In a template it is where they start.
    // Without a chosen start it is the first city, or else the first place.
    Coordinate GetPartyPosition() const;
    void SetPartyPosition(Coordinate position);   // stays inside the map
    bool HasPartyPosition() const;                // false if nobody chose it yet
    POI* GetPartyPlace() const;                   // the place they are in, nullptr = in the wild
    int GetHours() const;         // the time in the world, see world/worldclock.h
    void PassTime(int hours);
    void RemovePlace(const POI& p);   // throws if a quest is about it or another place lies inside

    //ruleset
    const Ruleset& GetRuleset() const;
    void SetRuleset(std::unique_ptr<Ruleset> newRuleset);

    // What the players have together. In a template it is what they start with.
    int GetGold() const;
    void AddGold(int amount);   // less than 0 to pay, throws if they don't have enough

    //quests (the campaign owns every quest, others only hold a reference)
    Quest& AddQuest(std::unique_ptr<Quest> q);
    const std::vector<std::unique_ptr<Quest>>& GetQuests() const;
    void RemoveQuest(const Quest& q);   // throws if an NPC still gives it or it is the main quest

    // The quest that every player gets at the start, one of the quests above (nullptr = none)
    const Quest* GetMainQuest() const;
    void SetMainQuest(const Quest* q);

    // Things that can happen on the road, made by the creator. They come on top of the built-in ones.
    const std::vector<TravelEvent>& GetTravelEvents() const;
    void SetTravelEvents(const std::vector<TravelEvent>& events);   // throws if a text is empty or needed is not 1-30

    // What the players can make, see campaign/recipe.h
    const std::vector<Recipe>& GetRecipes() const;
    void SetRecipes(const std::vector<Recipe>& list);   // throws if a recipe is not complete or an item doesn't exist

    //items (every item that exists in this campaign, drops refer to them by ID)
    Item& AddItem(std::unique_ptr<Item> i);   // the ID must be new
    const std::vector<std::unique_ptr<Item>>& GetItems() const;
    const Item* GetItem(ItemID id) const;     // null if it doesn't exist
    ItemID NextItemID() const;                // an ID that is still free
    void RemoveItem(ItemID id);               // throws if a drop, a shop, a recipe, a quest or the starting items still use it

    //characters (the campaign owns every character, created through the CharacterFactory
    //with this campaign's ruleset so they start with valid health)
    PlayerCharacter& CreatePlayerCharacter(CharacterRace race, CharacterClass characterClass);
    NPC& CreateNPC(CharacterRace race, CharacterClass characterClass);
    Enemy& CreateEnemy(CharacterRace race, CharacterClass characterClass);
    PlayerCharacter& AddPlayerCharacter(std::unique_ptr<PlayerCharacter> c);   // one that was made or imported
    const std::vector<std::unique_ptr<Character>>& GetCharacters() const;
    void RemoveCharacter(const Character& c);   // throws if a place, player, group or quest still uses it

    //enemy groups
    EnemyGroup& AddGroup(std::unique_ptr<EnemyGroup> g);
    const std::vector<std::unique_ptr<EnemyGroup>>& GetGroups() const;
    void RemoveGroup(const EnemyGroup& g);      // throws if a place or quest still uses it
    // When a campaign starts: puts real enemies in the places instead of the groups, and gives every
    // place its own copy of an enemy that stands in more than one place
    void SpawnGroups();
    // The creator makes the enemies for 4 players. More players make them tougher, fewer make them weaker.
    void FitEnemiesToPlayers();   // only once, when a campaign starts

    //players
    Player& AddPlayer(std::unique_ptr<Player> p);
    void AddPlayer(std::vector<std::unique_ptr<Player>> p); //only works when players are empty
    const std::vector<std::unique_ptr<Player>>& GetPlayers() const;
    // The game leader decides for the group and plays along. Without a choice it is the first player.
    Player* GetLeader() const;   // nullptr = there are no players
    void SetLeader(const Player& p);   // must be a player of this campaign
    int GetMinPlayers() const;
    int GetMaxPlayers() const;
    void SetPlayerLimits(int min, int max);   // min at least 1, max not below min or the players already in

    //rules for new characters
    StatMethod GetStatMethod() const;
    void SetStatMethod(StatMethod method);
    int GetStatPoints() const;           // what new characters divide with "Divide points"
    void SetStatPoints(int points);      // 0 or more
    int GetPointsPerLevel() const;       // stat points a character gets with every new level
    void SetPointsPerLevel(int points);  // 0 or more
    void AddStartingItem(ItemID id);      // must be an item of this campaign
    void RemoveStartingItem(ItemID id);
    const std::vector<ItemID>& GetStartingItems() const;

private:
    Enemy& CopyEnemy(const Enemy& original, const std::string& name);

    Map map;
    std::optional<Coordinate> partyPosition;
    int hours = 9;   // since midnight of the first day
    int gold = 30;
    std::vector<std::unique_ptr<Player>> players;
    int leader = 0;   // position in players
    int minPlayers = 2;   // it is a game for a group
    int maxPlayers = 4;
    StatMethod statMethod = StatMethod::ROLL;
    int statPoints = 27;
    int pointsPerLevel = 0;
    std::vector<ItemID> startingItems;   // every new character gets a copy of these
    std::string name;
    std::string description;
    std::string prologue;
    std::string prologueVideo;
    bool custom = false;
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition (owns): de Campaign is eigenaar van zijn actieve ruleset via unique_ptr.
    // Er is altijd precies een eigenaar en de ruleset wordt automatisch verwijderd met de
    // Campaign.
    // Vereiste 40: 2 useful and correct smart pointers
    // De Campaign is de enige eigenaar van haar ruleset. unique_ptr verwijdert ze automatisch en
    // bij SetRuleset() de vorige.
    std::unique_ptr<Ruleset> ruleset;
    std::vector<std::unique_ptr<Quest>> quests;
    const Quest* mainQuest = nullptr;   // points into quests
    std::vector<std::unique_ptr<Character>> characters;
    std::vector<std::unique_ptr<Item>> items;
    std::vector<std::unique_ptr<EnemyGroup>> groups;
    std::vector<TravelEvent> travelEvents;
    std::vector<Recipe> recipes;

signals:

    //ruleset
    void RulesetChanged();

};

} // namespace cforge

#endif // CAMPAIGN_H
