#include "character/characterfactory.h"
#include <stdexcept>
#include "mechanics/ruleset/ruleset.h"

namespace cforge
{

// Private helper: the anonymous namespace makes it visible in this file only
namespace
{
// Shared setup for every character type: race and class first, because the
// ruleset needs them to calculate the starting health
void Setup(Character& c, CharacterRace race, CharacterClass characterClass, const Ruleset& rules)
{
    c.SetRace(race);
    c.SetCharacterClass(characterClass);

    const int health = rules.MaxHealth(c);
    c.SetMaxHealth(health);   // max first, because SetHealth is clamped to the max
    c.SetHealth(health);
}

void CheckUnset(CharacterRace race, CharacterClass characterClass)
{
    if (race == CharacterRace::UNSET || characterClass == CharacterClass::UNSET)
    {
        throw std::invalid_argument("race and class must be set to create a character");
    }
}
}

std::unique_ptr<PlayerCharacter> CharacterFactory::CreatePlayerCharacter(CharacterRace race, CharacterClass characterClass, const Ruleset& rules)
{
    CheckUnset(race, characterClass);
    auto c = std::make_unique<PlayerCharacter>();
    Setup(*c, race, characterClass, rules);
    return c;
}

std::unique_ptr<NPC> CharacterFactory::CreateNPC(CharacterRace race, CharacterClass characterClass, const Ruleset& rules)
{
    CheckUnset(race, characterClass);
    auto c = std::make_unique<NPC>();
    Setup(*c, race, characterClass, rules);
    return c;
}

std::unique_ptr<Enemy> CharacterFactory::CreateEnemy(CharacterRace race, CharacterClass characterClass, const Ruleset& rules)
{
    CheckUnset(race, characterClass);
    auto c = std::make_unique<Enemy>();
    Setup(*c, race, characterClass, rules);
    return c;
}

} // namespace cforge
