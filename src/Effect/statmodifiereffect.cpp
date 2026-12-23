#include "statmodifiereffect.h"
#include <stdexcept>
#include "character/character.h"

namespace
{
std::string StatName(CharacterStats stat)
{
    switch (stat)
    {
    case CharacterStats::STRENGTH: return "strength";
    case CharacterStats::DEXTERITY: return "dexterity";
    case CharacterStats::CONSTITUTION: return "constitution";
    case CharacterStats::INTELLIGENCE: return "intelligence";
    case CharacterStats::WISDOM: return "wisdom";
    case CharacterStats::CHARISMA: return "charisma";
    case CharacterStats::COUNT: break;
    }
    return "unknown stat";
}
}

StatModifierEffect::StatModifierEffect(CharacterStats stat, int amount)
    : stat{stat}, amount{amount}
{
    // COUNT is only the size of the stat array, not a real stat
    if (stat == CharacterStats::COUNT)
        throw std::invalid_argument("Not a valid stat");

    // A modifier of 0 would do nothing
    if (amount == 0)
        throw std::invalid_argument("A stat modifier can't be 0");
}

void StatModifierEffect::Apply(Character& target, const Ruleset& rules) const
{
    // The ruleset checks that the new value stays inside its allowed range
    target.ChangeStat(stat, amount, rules);
}

std::string StatModifierEffect::Describe() const
{
    std::string sign = amount > 0 ? "+" : "";
    return sign + std::to_string(amount) + " " + StatName(stat);
}
