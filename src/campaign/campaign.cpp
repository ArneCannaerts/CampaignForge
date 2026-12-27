#include "campaign/campaign.h"
#include <algorithm>
#include <stdexcept>
#include "campaign/quest.h"
#include "mechanics/ruleset/dnd5eruleset.h"
#include "world/poi.h"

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
        if (q->GetTarget() == &c)
            throw std::logic_error("The quest " + q->GetTitle() + " is about this character");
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
    }
    for (const std::unique_ptr<Character>& c : characters)
    {
        if (c->IsEnemy() && static_cast<const Enemy&>(*c).GetDrops().Contains(id))
            throw std::logic_error(c->GetInfo().name + " still drops this item");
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
