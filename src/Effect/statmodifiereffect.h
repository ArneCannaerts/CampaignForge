#ifndef STATMODIFIEREFFECT_H
#define STATMODIFIEREFFECT_H

#include "effect.h"
#include "character/characterstat.h"

namespace cforge
{

class StatModifierEffect : public Effect
{
public:
    StatModifierEffect(StatType stat, int amount);

    void Apply(Character& target, const Ruleset& rules) const override;

    std::string Describe() const override;
    EffectKind GetKind() const override;
    std::unique_ptr<Effect> Clone() const override;

    StatType GetStat() const;
    int GetAmount() const;

private:
    StatType stat;
    int amount;
};

} // namespace cforge

#endif // STATMODIFIEREFFECT_H
