#include "damageeffect.h"
#include "character/character.h"

DamageEffect::DamageEffect(const DiceRoll& roll, DamageTypes type)
    : roll{roll}, type{type}
{
}

void DamageEffect::Apply(Character& target, const Ruleset&) const
{
    int amount = roll.Roll();

    // DamageCharacter() refuses amounts below 1, so a roll that comes out at 0 does nothing.
    // Once Character::TakeDamage(const DamageInstance&) exists, call that instead so that enemy
    // immunities to 'type' apply.
    if (amount >= 1)
        target.DamageCharacter(amount);
}

std::string DamageEffect::Describe() const
{
    return "Deals " + roll.ToString() + " " + ToString(type) + " damage";
}
