#ifndef HEALEFFECT_H
#define HEALEFFECT_H

#include "effect.h"
#include "mechanics/dice/diceroll.h"

class HealEffect : public Effect
{
public:
    explicit HealEffect(const DiceRoll& roll);

    void Apply(Character& target, const Ruleset& rules) const override;

    std::string Describe() const override;
    EffectKind GetKind() const override;
    std::unique_ptr<Effect> Clone() const override;

    const DiceRoll& GetRoll() const;

private:
    DiceRoll roll;
};

#endif // HEALEFFECT_H
