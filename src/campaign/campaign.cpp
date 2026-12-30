#include "campaign/campaign.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include "campaign/quest.h"
#include "mechanics/ruleset/dnd5eruleset.h"
#include "world/poi.h"
#include "world/shop.h"

namespace cforge
{

Campaign::Campaign(QObject *parent)
    : QObject{parent},
    ruleset{std::make_unique<DnD5eRuleset>()}   // every campaign starts as standard 5e
{
}

Campaign::~Campaign() = default;

//name and description
const std::string& Campaign::GetName() const
{
    return name;
}

void Campaign::SetName(const std::string& newName)
{
    if (newName.empty())
        throw std::invalid_argument("A campaign needs a name");

    name = newName;
}

const std::string& Campaign::GetDescription() const
{
    return description;
}

void Campaign::SetDescription(const std::string& text)
{
    description = text;
}

//map
Map& Campaign::GetMap()
{
    return map;
}

const Map& Campaign::GetMap() const
{
    return map;
}

Coordinate Campaign::GetPartyPosition() const
{
    if (partyPosition)
        return *partyPosition;

    const std::vector<POI*> places = map.GetPlacesInside(nullptr);
    for (const POI* place : places)
    {
        if (place->GetKind() == POIKind::CITY)
            return place->GetCoordinates();
    }
    return places.empty() ? Coordinate{MAP_WIDTH / 2, MAP_HEIGHT / 2} : places.front()->GetCoordinates();
}

void Campaign::SetPartyPosition(Coordinate position)
{
    partyPosition = Coordinate{std::clamp(position.x, 0, MAP_WIDTH), std::clamp(position.y, 0, MAP_HEIGHT)};
}

bool Campaign::HasPartyPosition() const
{
    return partyPosition.has_value();
}

POI* Campaign::GetPartyPlace() const
{
    const Coordinate position = GetPartyPosition();
    for (POI* place : map.GetPlacesInside(nullptr))
    {
        if (place->GetCoordinates().x == position.x && place->GetCoordinates().y == position.y)
            return place;
    }
    return nullptr;
}

//ruleset
const Ruleset& Campaign::GetRuleset() const
{
    return *ruleset;   // dereference: hand out the object, not the owning pointer
}

void Campaign::SetRuleset(std::unique_ptr<Ruleset> newRuleset)
{
    if (!newRuleset)
    {
        throw std::invalid_argument("A campaign must always have a ruleset");
    }
    // Vereiste 5: useful and correct polymorphism (explain why)
    // Polymorfisme: de Campaign kan eender welke Ruleset-subklasse bewaren (DnD5eRuleset nu,
    // later een CustomRuleset). De rest van de code blijft ongewijzigd werken omdat het enkel de
    // Ruleset-interface gebruikt.
    ruleset = std::move(newRuleset);   // unique_ptr can't be copied, only moved
    emit RulesetChanged();
}

//quests
Quest& Campaign::AddQuest(std::unique_ptr<Quest> q)
{
    if (!q)
    {
        throw std::invalid_argument("Quest cannot be null");
    }
    quests.push_back(std::move(q));
    return *quests.back();
}

const std::vector<std::unique_ptr<Quest>>& Campaign::GetQuests() const
{
    return quests;
}

//characters
PlayerCharacter& Campaign::CreatePlayerCharacter(CharacterRace race, CharacterClass characterClass)
{
    auto c = CharacterFactory::CreatePlayerCharacter(race, characterClass, *ruleset);
    PlayerCharacter& ref = *c;   // keep a typed reference before ownership moves into the list
    characters.push_back(std::move(c));
    return ref;
}

NPC& Campaign::CreateNPC(CharacterRace race, CharacterClass characterClass)
{
    auto c = CharacterFactory::CreateNPC(race, characterClass, *ruleset);
    NPC& ref = *c;
    characters.push_back(std::move(c));
    return ref;
}

Enemy& Campaign::CreateEnemy(CharacterRace race, CharacterClass characterClass)
{
    auto c = CharacterFactory::CreateEnemy(race, characterClass, *ruleset);
    Enemy& ref = *c;
    characters.push_back(std::move(c));
    return ref;
}

const std::vector<std::unique_ptr<Character>>& Campaign::GetCharacters() const
{
    return characters;
}

//players
Player& Campaign::AddPlayer(std::unique_ptr<Player> p)
{
    if (!p)
    {
        throw std::invalid_argument("Player cannot be null");
    }
    if (static_cast<int>(players.size()) >= maxPlayers)
    {
        throw std::logic_error("the campaign is full");
    }
    players.push_back(std::move(p));
    return *players.back();
}

void Campaign::AddPlayer(std::vector<std::unique_ptr<Player>> p)
{
    if (!players.empty())
    {
        throw std::logic_error("players can only be added in bulk when the campaign has none yet");
    }
    if (static_cast<int>(p.size()) > maxPlayers)
    {
        throw std::logic_error("too many players for this campaign");
    }
    for (const auto& player : p)
    {
        if (!player)
        {
            throw std::invalid_argument("Player cannot be null");
        }
    }
    players = std::move(p);
}

const std::vector<std::unique_ptr<Player>>& Campaign::GetPlayers() const
{
    return players;
}

int Campaign::GetMaxPlayers() const
{
    return maxPlayers;
}

Player* Campaign::GetLeader() const
{
    return players.empty() ? nullptr : players[leader].get();
}

void Campaign::SetLeader(const Player& p)
{
    for (int i = 0; i < static_cast<int>(players.size()); i++)
    {
        if (players[i].get() == &p)
        {
            leader = i;
            return;
        }
    }
    throw std::invalid_argument("The leader must be a player of this campaign");
}

int Campaign::GetMinPlayers() const
{
    return minPlayers;
}

void Campaign::SetPlayerLimits(int min, int max)
{
    if (min < 1)
    {
        throw std::invalid_argument("A campaign needs at least one player");
    }
    if (max < min)
    {
        throw std::invalid_argument("The maximum number of players can't be below the minimum");
    }
    if (max < static_cast<int>(players.size()))
    {
        throw std::invalid_argument("There are already more players than that in the campaign");
    }
    minPlayers = min;
    maxPlayers = max;
}

//items
Item& Campaign::AddItem(std::unique_ptr<Item> i)
{
    if (!i)
    {
        throw std::invalid_argument("Item cannot be null");
    }
    if (GetItem(i->GetID()) != nullptr)
    {
        throw std::invalid_argument("There is already an item with this ID");
    }
    items.push_back(std::move(i));
    return *items.back();
}

const std::vector<std::unique_ptr<Item>>& Campaign::GetItems() const
{
    return items;
}

const Item* Campaign::GetItem(ItemID id) const
{
    for (const std::unique_ptr<Item>& i : items)
    {
        if (i->GetID() == id)
            return i.get();
    }
    // Vereiste 46: useful usage of nullptr
    // GetItem() geeft nullptr terug als geen item dit ID heeft. De aanroeper kan dat controleren
    // voor hij de pointer gebruikt.
    return nullptr;
}

ItemID Campaign::NextItemID() const
{
    ItemID highest = 0;
    for (const std::unique_ptr<Item>& i : items)
        highest = std::max(highest, i->GetID());

    return highest + 1;
}

//player characters that were made outside the campaign
PlayerCharacter& Campaign::AddPlayerCharacter(std::unique_ptr<PlayerCharacter> c)
{
    if (!c)
    {
        throw std::invalid_argument("Character cannot be null");
    }
    PlayerCharacter& ref = *c;
    characters.push_back(std::move(c));
    return ref;
}

// Removing: other objects point at quests, characters and items without owning them.
// Each function first checks that nobody does, so a pointer or ID can never be left behind.
const Quest* Campaign::GetMainQuest() const
{
    return mainQuest;
}

void Campaign::SetMainQuest(const Quest* q)
{
    mainQuest = q;
}

void Campaign::RemoveQuest(const Quest& q)
{
    if (mainQuest == &q)
        throw std::logic_error("This is still the main quest");

    for (const std::unique_ptr<Character>& c : characters)
    {
        if (c->IsEnemy() || c->EarnsXp())
            continue;   // only NPCs give quests

        const std::vector<Quest*>& given = static_cast<const NPC&>(*c).GetQuests();
        if (std::find(given.begin(), given.end(), &q) != given.end())
            throw std::logic_error(c->GetInfo().name + " still gives this quest");
    }
    for (const std::unique_ptr<POI>& p : map.GetPois())
    {
        if (p->GetRevealQuest() == &q)
            throw std::logic_error(p->GetName() + " is hidden until the players get this quest");
    }
    for (const std::unique_ptr<Quest>& other : quests)
    {
        const std::vector<const Quest*>& after = other->GetAfter();
        if (std::find(after.begin(), after.end(), &q) != after.end())
            throw std::logic_error("The quest " + other->GetTitle() + " comes after this one");
    }
    quests.erase(std::remove_if(quests.begin(), quests.end(),
                                [&q](const std::unique_ptr<Quest>& own) { return own.get() == &q; }),
                 quests.end());
}

void Campaign::RemoveCharacter(const Character& c)
{
    for (const std::unique_ptr<POI>& p : map.GetPois())
    {
        if (p->RefersTo(c))
            throw std::logic_error(p->GetName() + " still uses this character");
    }
    for (const std::unique_ptr<Player>& p : players)
    {
        if (p->GetCharacter() == &c)
            throw std::logic_error("A player still plays this character");
    }
    for (const std::unique_ptr<Quest>& q : quests)
    {
        const std::vector<const Character*>& targets = q->GetTargets();
        if (std::find(targets.begin(), targets.end(), &c) != targets.end())
            throw std::logic_error("The quest " + q->GetTitle() + " is about this character");
    }
    if (c.IsEnemy())
    {
        for (const std::unique_ptr<EnemyGroup>& g : groups)
        {
            if (g->GetAmount(static_cast<const Enemy&>(c)) > 0)
                throw std::logic_error("The group " + g->GetName() + " still uses this enemy");
        }
    }
    characters.erase(std::remove_if(characters.begin(), characters.end(),
                                    [&c](const std::unique_ptr<Character>& own) { return own.get() == &c; }),
                     characters.end());
}

void Campaign::RemoveItem(ItemID id)
{
    if (std::find(startingItems.begin(), startingItems.end(), id) != startingItems.end())
        throw std::logic_error("New characters still start with this item");

    for (const std::unique_ptr<POI>& p : map.GetPois())
    {
        if (p->GetDrops().Contains(id))
            throw std::logic_error(p->GetName() + " still drops this item");
        if (p->GetHiddenUntil() == HiddenUntil::ITEM && p->GetRevealItem() == id)
            throw std::logic_error(p->GetName() + " is hidden until the players have this item");
        if (p->GetKind() == POIKind::SHOP)
        {
            const std::vector<Ware>& wares = static_cast<const Shop&>(*p).GetWares();
            if (std::any_of(wares.begin(), wares.end(), [id](const Ware& w) { return w.item == id; }))
                throw std::logic_error(p->GetName() + " still sells this item");
        }
    }
    for (const std::unique_ptr<Character>& c : characters)
    {
        if (c->IsEnemy() && static_cast<const Enemy&>(*c).GetDrops().Contains(id))
            throw std::logic_error(c->GetInfo().name + " still drops this item");
    }
    for (const Recipe& r : recipes)
    {
        if (r.result == id
            || std::any_of(r.ingredients.begin(), r.ingredients.end(), [id](const Ingredient& i) { return i.item == id; }))
            throw std::logic_error("A crafting recipe uses this item");
    }
    for (const std::unique_ptr<Quest>& q : quests)
    {
        if (q->GetGoal() == QuestGoal::OBTAIN_ITEM && q->GetItem() == id)
            throw std::logic_error("The quest " + q->GetTitle() + " is about this item");
    }
    items.erase(std::remove_if(items.begin(), items.end(),
                               [id](const std::unique_ptr<Item>& own) { return own->GetID() == id; }),
                items.end());
}

//rules for new characters
StatMethod Campaign::GetStatMethod() const
{
    return statMethod;
}

void Campaign::SetStatMethod(StatMethod method)
{
    statMethod = method;
}

int Campaign::GetStatPoints() const
{
    return statPoints;
}

void Campaign::SetStatPoints(int points)
{
    if (points < 0)
        throw std::invalid_argument("Stat points can't be negative");
    statPoints = points;
}

int Campaign::GetPointsPerLevel() const
{
    return pointsPerLevel;
}

void Campaign::SetPointsPerLevel(int points)
{
    if (points < 0)
        throw std::invalid_argument("Points per level can't be negative");
    pointsPerLevel = points;
}

void Campaign::AddStartingItem(ItemID id)
{
    if (GetItem(id) == nullptr)
    {
        throw std::invalid_argument("This item doesn't exist in the campaign");
    }
    if (std::find(startingItems.begin(), startingItems.end(), id) == startingItems.end())
        startingItems.push_back(id);
}

void Campaign::RemoveStartingItem(ItemID id)
{
    startingItems.erase(std::remove(startingItems.begin(), startingItems.end(), id), startingItems.end());
}

const std::vector<ItemID>& Campaign::GetStartingItems() const
{
    return startingItems;
}

bool Campaign::IsCustom() const
{
    return custom;
}

void Campaign::SetCustom(bool c)
{
    custom = c;
}

const std::string& Campaign::GetPrologue() const
{
    return prologue;
}

void Campaign::SetPrologue(const std::string& text)
{
    prologue = text;
}

const std::string& Campaign::GetPrologueVideo() const
{
    return prologueVideo;
}

void Campaign::SetPrologueVideo(const std::string& video)
{
    prologueVideo = video;
}

void Campaign::RemovePlace(const POI& p)
{
    for (const std::unique_ptr<Quest>& q : quests)
    {
        if (q->GetPlace() == &p)
            throw std::logic_error("The quest " + q->GetTitle() + " is about this place");
    }
    for (const std::unique_ptr<POI>& other : map.GetPois())
    {
        if (other->GetRevealPlace() == &p)
            throw std::logic_error(other->GetName() + " is hidden until the players solve the puzzle here");
    }
    for (const std::unique_ptr<Character>& c : characters)
    {
        if (c->IsEnemy() || c->EarnsXp())
            continue;
        const std::vector<Topic>& topics = static_cast<const NPC&>(*c).GetTopics();
        if (std::any_of(topics.begin(), topics.end(), [&p](const Topic& topic) { return topic.place == &p; }))
            throw std::logic_error(c->GetInfo().name + " still tells the players where this is");
    }
    map.RemovePoi(p);
}

//enemy groups
EnemyGroup& Campaign::AddGroup(std::unique_ptr<EnemyGroup> g)
{
    if (!g)
    {
        throw std::invalid_argument("Group cannot be null");
    }
    groups.push_back(std::move(g));
    return *groups.back();
}

const std::vector<std::unique_ptr<EnemyGroup>>& Campaign::GetGroups() const
{
    return groups;
}

void Campaign::RemoveGroup(const EnemyGroup& g)
{
    for (const std::unique_ptr<POI>& p : map.GetPois())
    {
        const std::vector<const EnemyGroup*>& used = p->GetGroups();
        if (std::find(used.begin(), used.end(), &g) != used.end())
            throw std::logic_error(p->GetName() + " still uses this group");
    }
    for (const std::unique_ptr<Quest>& q : quests)
    {
        if (q->GetTargetGroup() == &g)
            throw std::logic_error("The quest " + q->GetTitle() + " is about this group");
    }
    groups.erase(std::remove_if(groups.begin(), groups.end(),
                                [&g](const std::unique_ptr<EnemyGroup>& own) { return own.get() == &g; }),
                 groups.end());
}

Enemy& Campaign::CopyEnemy(const Enemy& original, const std::string& name)
{
    Enemy& copy = CreateEnemy(original.GetRace(), original.GetCharacterClass());
    copy.SetName(name);
    copy.SetAge(original.GetInfo().age);
    copy.SetIcon(original.GetInfo().icon);
    for (int i = 0; i < static_cast<int>(StatType::COUNT); i++)
        copy.SetStat(static_cast<StatType>(i), original.GetStat(static_cast<StatType>(i)), *ruleset);
    copy.SetMaxHealth(original.GetMaxHealth());
    copy.SetHealth(original.GetMaxHealth());
    copy.SetChallangeRating(original.GetChallangeRating());
    for (DamageTypes type : original.GetImmunities())
        copy.AddImmunity(type);
    copy.SetDrops(original.GetDrops());

    copy.CopyBelongings(original);
    return copy;
}

void Campaign::SpawnGroups()
{
    std::map<const EnemyGroup*, std::vector<const Character*>> spawned;
    std::map<const Enemy*, int> placed;   // in how many places each enemy stands
    for (const std::unique_ptr<POI>& p : map.GetPois())
    {
        const std::vector<Enemy*> present = p->GetEnemies();   // a copy, because it changes below
        for (Enemy* enemy : present)
        {
            const int number = ++placed[enemy];
            if (number == 1)
                continue;
            Enemy& copy = CopyEnemy(*enemy, enemy->GetInfo().name + " " + std::to_string(number));
            p->RemoveEnemy(*enemy);
            p->AddEnemy(copy);
            for (const std::unique_ptr<Quest>& q : quests)   // a quest about this enemy is about all of them
            {
                std::vector<const Character*> targets = q->GetTargets();
                if (std::find(targets.begin(), targets.end(), enemy) == targets.end())
                    continue;
                targets.push_back(&copy);
                q->SetTargets(targets);
            }
        }

        const std::vector<const EnemyGroup*> used = p->GetGroups();   // a copy, because it gets emptied
        for (const EnemyGroup* group : used)
        {
            for (const GroupMember& member : group->GetMembers())
            {
                for (int i = 1; i <= member.amount; i++)
                {
                    const std::string name = member.enemy->GetInfo().name;
                    Enemy& enemy = CopyEnemy(*member.enemy, member.amount == 1 ? name : name + " " + std::to_string(i));
                    p->AddEnemy(enemy);
                    spawned[group].push_back(&enemy);
                }
            }
            p->RemoveGroup(*group);
        }
    }
    for (const std::unique_ptr<Quest>& q : quests)
    {
        if (spawned.count(q->GetTargetGroup()) > 0)
            q->SetTargets(spawned[q->GetTargetGroup()]);
    }
}

void Campaign::FitEnemiesToPlayers()
{
    const double part = static_cast<double>(players.size()) / 4;
    for (const std::unique_ptr<Character>& c : characters)
    {
        if (!c->IsEnemy())
            continue;
        c->SetMaxHealth(std::max(1, static_cast<int>(c->GetMaxHealth() * part)));
        c->SetHealth(c->GetMaxHealth());
    }
}

int Campaign::GetHours() const
{
    return hours;
}

void Campaign::PassTime(int passed)
{
    if (passed < 0)
        throw std::invalid_argument("Time can't go back");
    hours += passed;
}

int Campaign::GetGold() const
{
    return gold;
}

void Campaign::AddGold(int amount)
{
    if (gold + amount < 0)
        throw std::invalid_argument("There is not enough gold");
    gold += amount;
}

// ---- Crafting ----

const std::vector<Recipe>& Campaign::GetRecipes() const
{
    return recipes;
}

void Campaign::SetRecipes(const std::vector<Recipe>& list)
{
    for (const Recipe& recipe : list)
    {
        if (GetItem(recipe.result) == nullptr)
            throw std::invalid_argument("Choose what the recipe makes");
        if (recipe.ingredients.empty())
            throw std::invalid_argument("A recipe needs at least one material");
        std::map<ItemID, int> seen;
        for (const Ingredient& i : recipe.ingredients)
        {
            if (GetItem(i.item) == nullptr || i.amount < 1 || ++seen[i.item] > 1)
                throw std::invalid_argument("Every material is an item of the campaign, listed once, with an amount of 1 or more");
        }
    }
    recipes = list;
}

// ---- Travel events ----

const std::vector<TravelEvent>& Campaign::GetTravelEvents() const
{
    return travelEvents;
}

void Campaign::SetTravelEvents(const std::vector<TravelEvent>& events)
{
    for (const TravelEvent& e : events)
    {
        if (e.title.empty() || e.story.empty() || e.successText.empty() || e.failureText.empty())
            throw std::invalid_argument("Fill in the title and the three texts first");
        if (e.needed < 1 || e.needed > 30)
            throw std::invalid_argument("The number to reach is between 1 and 30");
    }
    travelEvents = events;
}

} // namespace cforge
