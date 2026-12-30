
#include "consumable.h"
#include <stdexcept>

namespace cforge
{

Consumable::Consumable(ItemID id)
    : Item{id}
{
}

Consumable::Consumable(const Consumable& other)
    : Item{other}, duration{other.duration}, uses{other.uses}
{
    for (const std::unique_ptr<Effect>& effect : other.effects)
        effects.push_back(effect->Clone());
}

// Duration
int Consumable::GetDuration() const
{
    return duration;
}

void Consumable::SetDuration(int d)
{
    if (d < 0)   // 0 = instant effect
        throw std::invalid_argument("Duration can't be negative");

    duration = d;
}

// Uses
int Consumable::GetUses() const
{
    return uses;
}

void Consumable::SetUses(int u)
{
    if (u < 0)   // 0 = used up
        throw std::invalid_argument("Uses can't be negative");

    uses = u;
}

// Effects
void Consumable::ClearEffects()
{
    effects.clear();
}

void Consumable::AddEffect(std::unique_ptr<Effect> effect)
{
    if (!effect)
        throw std::invalid_argument("Effect can't be null");

    effects.push_back(std::move(effect));
}

const std::vector<std::unique_ptr<Effect>>& Consumable::GetEffects() const
{
    return effects;
}

// Consumption
// Vereiste 43: 2 useful (modern) call-by-references
// target is een referentie, dus het effect (genezen, schade, stat verhogen) komt op het echte
// character terecht en niet op een kopie.
void Consumable::Use(Character& target, const Ruleset& rules)
{
    if (uses <= 0)   // used up: nothing happens
        return;

    // Vereiste 27: useful proven (dynamic) polymorphism
    // effects bevat Effect-pointers naar HealEffect, DamageEffect of StatModifierEffect. Apply() is
    // virtueel, dus tijdens het uitvoeren wordt automatisch het juiste effect toegepast: een potion
    // geneest, vergif doet schade.
    for (const auto& effect : effects)
        effect->Apply(target, rules);

    --uses;
}

bool Consumable::IsConsumed() const
{
    return uses <= 0;
}

// Type
ItemType Consumable::GetType() const
{
    return ItemType::CONSUMABLE;
}

std::string Consumable::GetSummary() const
{
    std::string summary = Item::GetSummary() + "\nConsumable, " + std::to_string(uses)
                          + " use(s), duration " + std::to_string(duration);

    for (const auto& effect : effects)
        summary += "\n- " + effect->Describe();

    return summary;
}

std::unique_ptr<Item> Consumable::Clone() const
{
    return std::make_unique<Consumable>(*this);
}

} // namespace cforge
