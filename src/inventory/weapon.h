
#ifndef WEAPON_H
#define WEAPON_H

#include "item.h"
#include "combat/damage_enums.h"
#include <string>

enum class WeaponCategory
{
    MELEE,
    RANGED,
    MAGIC
};


inline std::string ToString(WeaponCategory value)
{
    switch (value)
    {
    case WeaponCategory::MELEE: return "Melee";
    case WeaponCategory::RANGED: return "Ranged";
    case WeaponCategory::MAGIC: return "Magic";
    }
    return "Unknown";
}

// Vereiste 4: useful and correct inheritance (explain why)
// Weapon erft van Item en hergebruikt alles wat items gemeen hebben (naam, gewicht, waarde, ID).
// Weapon voegt enkel toe wat uniek is voor wapens: damage, damage type, range, categorie en dual
// wield.
class Weapon : public Item
{
public:
    explicit Weapon(ItemID id);

    // Damage
    int GetDamage() const;
    void SetDamage(int damage);

    // Damage type
    DamageTypes GetDamageType() const;
    void SetDamageType(DamageTypes damageType);

    // Range
    int GetRange() const;
    void SetRange(int range);

    // Category
    WeaponCategory GetCategory() const;
    void SetCategory(WeaponCategory category);

    // Dual wielding
    bool CanDualWield() const;
    void SetCanDualWield(bool canDualWield);

    //type
    ItemType GetType() const override;

    // Summary and equipping
    std::string GetSummary() const override;
    bool IsEquippable() const override;

private:
    int damage = 0;
    DamageTypes damageType = DamageTypes::BLUDGEONING;
    int range = 0;
    WeaponCategory category = WeaponCategory::MELEE;
    bool canDualWield = false;
};

#endif // WEAPON_H
