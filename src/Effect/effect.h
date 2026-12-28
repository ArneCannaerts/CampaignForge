#ifndef EFFECT_H
#define EFFECT_H
#include <memory>
#include <string>

namespace cforge
{

enum class EffectKind
{
    HEAL,
    DAMAGE,
    STAT_MODIFIER
};

inline std::string ToString(EffectKind value)
{
    switch (value)
    {
    case EffectKind::HEAL: return "Heal";
    case EffectKind::DAMAGE: return "Damage";
    case EffectKind::STAT_MODIFIER: return "Stat modifier";
    }
    return "Unknown";
}

//forward declarations
class Character;
class Ruleset;

class Effect
{

protected:

    Effect() = default;

public:

    virtual ~Effect() = default;

    virtual void Apply(Character& target, const Ruleset& rules) const = 0;

    virtual std::string Describe() const = 0;

    // Tells which kind of effect this is (used when saving, so no dynamic_cast is needed)
    virtual EffectKind GetKind() const = 0;

    virtual std::unique_ptr<Effect> Clone() const = 0;   // a copy of the real type
};

} // namespace cforge

#endif // EFFECT_H
