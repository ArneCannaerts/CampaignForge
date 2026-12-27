
#include "consumable.h"
#include <stdexcept>

Consumable::Consumable(ItemID id)
    : Item{id}
{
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
void Consumable::Use(Character& target, const Ruleset& rules)
{
    if (uses <= 0)   // used up: nothing happens
        return;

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
    // Copied by hand, because the unique_ptrs of the effects can't be copied
    auto copy = std::make_unique<Consumable>(GetID());
    copy->SetName(GetName());
    copy->SetDesc(GetDesc());
    copy->SetWeight(GetWeight());
    copy->SetValue(GetValue());
    copy->SetDuration(duration);
    copy->SetUses(uses);
    for (const std::unique_ptr<Effect>& effect : effects)
        copy->AddEffect(effect->Clone());
    return copy;
}
