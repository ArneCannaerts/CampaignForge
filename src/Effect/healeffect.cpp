#include "healeffect.h"
#include "character/character.h"

namespace cforge
{

HealEffect::HealEffect(const DiceRoll& roll)
    : roll{roll}
{
}

void HealEffect::Apply(Character& target, const Ruleset&) const
{
    int amount = roll.Roll();

    // Heal() refuses amounts below 1, so a roll like 1d4-3 that comes out at 0 heals nothing.
    if (amount >= 1)
        target.Heal(amount);
}

std::string HealEffect::Describe() const
{
    return "Heals " + roll.ToString();
}

EffectKind HealEffect::GetKind() const
{
    return EffectKind::HEAL;
}

const DiceRoll& HealEffect::GetRoll() const
{
    return roll;
}

std::unique_ptr<Effect> HealEffect::Clone() const
{
    return std::make_unique<HealEffect>(*this);
}

} // namespace cforge
