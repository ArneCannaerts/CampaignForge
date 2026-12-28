#include "statmodifiereffect.h"
#include <stdexcept>
#include "character/character.h"

namespace cforge
{

namespace
{
std::string StatName(StatType stat)
{
    switch (stat)
    {
    case StatType::STRENGTH: return "strength";
    case StatType::DEXTERITY: return "dexterity";
    case StatType::CONSTITUTION: return "constitution";
    case StatType::INTELLIGENCE: return "intelligence";
    case StatType::WISDOM: return "wisdom";
    case StatType::CHARISMA: return "charisma";
    case StatType::COUNT: break;
    }
    return "unknown stat";
}
}

StatModifierEffect::StatModifierEffect(StatType stat, int amount)
    : stat{stat}, amount{amount}
{
    // COUNT is only the size of the stat array, not a real stat
    if (stat == StatType::COUNT)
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

EffectKind StatModifierEffect::GetKind() const
{
    return EffectKind::STAT_MODIFIER;
}

StatType StatModifierEffect::GetStat() const
{
    return stat;
}

int StatModifierEffect::GetAmount() const
{
    return amount;
}

std::unique_ptr<Effect> StatModifierEffect::Clone() const
{
    return std::make_unique<StatModifierEffect>(*this);
}

} // namespace cforge
