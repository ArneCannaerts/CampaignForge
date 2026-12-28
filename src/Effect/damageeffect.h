#ifndef DAMAGEEFFECT_H
#define DAMAGEEFFECT_H

#include "effect.h"
#include "mechanics/dice/diceroll.h"
#include "combat/damage_enums.h"

namespace cforge
{

class DamageEffect : public Effect
{
public:
    DamageEffect(const DiceRoll& roll, DamageTypes type);

    void Apply(Character& target, const Ruleset& rules) const override;

    std::string Describe() const override;
    EffectKind GetKind() const override;
    std::unique_ptr<Effect> Clone() const override;

    const DiceRoll& GetRoll() const;
    DamageTypes GetDamageType() const;

private:
    DiceRoll roll;
    DamageTypes type;
};

} // namespace cforge

#endif // DAMAGEEFFECT_H
