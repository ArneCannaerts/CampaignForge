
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

// Consumption
void Consumable::Use(Character& /*target*/)
{
    // The effects are applied to the target here once the Effect classes exist.
    if (uses > 0)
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
    return Item::GetSummary() + "\nConsumable, " + std::to_string(uses) + " use(s), duration "
           + std::to_string(duration);
}
