
#include "consumable.h"
#include <stdexcept>

Consumable::Consumable(ItemID id)
    : Item{id}
{
}

// Effect
std::string Consumable::GetEffect() const
{
    return effect;
}

void Consumable::SetEffect(const std::string& e)
{
    effect = e;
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
void Consumable::UseItem()
{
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
