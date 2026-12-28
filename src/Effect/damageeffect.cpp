#include "damageeffect.h"
#include "character/character.h"

namespace cforge
{

DamageEffect::DamageEffect(const DiceRoll& roll, DamageTypes type)
    : roll{roll}, type{type}
{
}

void DamageEffect::Apply(Character& target, const Ruleset&) const
{
    int amount = roll.Roll();

    // TakeDamage() refuses amounts below 1, so a roll that comes out at 0 does nothing.
    // It is virtual, so an Enemy applies its immunity to 'type'.
    if (amount >= 1)
        target.TakeDamage(DamageInstance{type, amount});
}

std::string DamageEffect::Describe() const
{
    return "Deals " + roll.ToString() + " " + ToString(type) + " damage";
}

EffectKind DamageEffect::GetKind() const
{
    return EffectKind::DAMAGE;
}

const DiceRoll& DamageEffect::GetRoll() const
{
    return roll;
}

DamageTypes DamageEffect::GetDamageType() const
{
    return type;
}

std::unique_ptr<Effect> DamageEffect::Clone() const
{
    return std::make_unique<DamageEffect>(*this);
}

} // namespace cforge
