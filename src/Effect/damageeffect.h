#ifndef DAMAGEEFFECT_H
#define DAMAGEEFFECT_H

#include "effect.h"
#include "mechanics/dice/diceroll.h"
#include "combat/damage_enums.h"

class DamageEffect : public Effect
{
public:
    DamageEffect(const DiceRoll& roll, DamageTypes type);

    void Apply(Character& target, const Ruleset& rules) const override;

    std::string Describe() const override;

private:
    DiceRoll roll;
    DamageTypes type;
};

#endif // DAMAGEEFFECT_H
