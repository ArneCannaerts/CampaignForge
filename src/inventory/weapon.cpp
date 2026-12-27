
#include "weapon.h"
#include <stdexcept>
#include "character/loadout.h"

Weapon::Weapon(ItemID id)
    : Item{id}   // the Item part is built with the ID straight away
{
}

// Damage
const DiceRoll& Weapon::GetDamage() const
{
    return damage;
}

void Weapon::SetDamage(const DiceRoll& d)
{
    if (d.Max() < 1)   // a roll that can never do damage makes no sense for a weapon
        throw std::invalid_argument("Damage must be able to do at least 1 damage");

    damage = d;
}

DamageInstance Weapon::RollDamage(bool critical) const
{
    const DiceRoll roll = critical ? DiceRoll{damage.GetCount() * 2, damage.GetDie(), damage.GetBonus()} : damage;

    return DamageInstance{damageType, roll.Roll()};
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

// Hands
void Weapon::SetHandRequirement(bool n)
{
    TwoHands = n;
}

bool Weapon::TwoHandsRequired() const
{
    return TwoHands;
}

ItemType Weapon::GetType() const
{
    return ItemType::WEAPON;
}

std::string Weapon::GetSummary() const
{
    return Item::GetSummary() + "\n" + ToString(category) + " weapon, " + damage.ToString() + " "
           + ToString(damageType) + " damage, range " + std::to_string(range)
           + (TwoHands ? ", two-handed" : "") + (canDualWield ? ", can dual wield" : "");
}

bool Weapon::IsEquippable() const
{
    return true;
}

bool Weapon::EquipTo(Loadout& l, const CharacterStat& /*s*/) const
{
    return l.Equip(*this);
}

std::unique_ptr<Item> Weapon::Clone() const
{
    return std::make_unique<Weapon>(*this);
}
