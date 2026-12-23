
#include "weapon.h"
#include <stdexcept>

Weapon::Weapon(ItemID id)
    : Item{id}   // the Item part is built with the ID straight away
{
}

// Damage
int Weapon::GetDamage() const
{
    return damage;
}

void Weapon::SetDamage(int d)
{
    if (d < 0)
        throw std::invalid_argument("Damage can't be negative");

    damage = d;
}

// Damage type
DamageTypes Weapon::GetDamageType() const
{
    return damageType;
}

void Weapon::SetDamageType(DamageTypes d)
{
    damageType = d;
}

// Range
int Weapon::GetRange() const
{
    return range;
}

void Weapon::SetRange(int r)
{
    if (r < 0)
        throw std::invalid_argument("Range can't be negative");

    range = r;
}

// Category
WeaponCategory Weapon::GetCategory() const
{
    return category;
}

void Weapon::SetCategory(WeaponCategory c)
{
    category = c;
}

// Dual wielding
bool Weapon::CanDualWield() const
{
    return canDualWield;
}

void Weapon::SetCanDualWield(bool canDualWield)
{
    this->canDualWield = canDualWield;
}

ItemType Weapon::GetType() const
{
    return ItemType::WEAPON;
}
std::string Weapon::GetSummary() const
{
    return Item::GetSummary() + "\n" + ToString(category) + " weapon, " + std::to_string(damage) + " "
           + ToString(damageType) + " damage, range " + std::to_string(range)
           + (canDualWield ? ", can dual wield" : "");
}

bool Weapon::IsEquippable() const
{
    return true;
}
