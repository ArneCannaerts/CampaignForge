#include "campaign/campaign.h"
#include <stdexcept>
#include "campaign/quest.h"
#include "mechanics/ruleset/dnd5eruleset.h"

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
    players.push_back(std::move(p));
    return *players.back();
}

void Campaign::AddPlayer(std::vector<std::unique_ptr<Player>> p)
{
    if (!players.empty())
    {
        throw std::logic_error("players can only be added in bulk when the campaign has none yet");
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
