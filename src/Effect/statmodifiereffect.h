#ifndef STATMODIFIEREFFECT_H
#define STATMODIFIEREFFECT_H

#include "effect.h"
#include "character/characterstat.h"

class StatModifierEffect : public Effect
{
public:
    StatModifierEffect(CharacterStats stat, int amount);

    void Apply(Character& target, const Ruleset& rules) const override;

    std::string Describe() const override;

private:
    CharacterStats stat;
    int amount;
};

#endif // STATMODIFIEREFFECT_H
