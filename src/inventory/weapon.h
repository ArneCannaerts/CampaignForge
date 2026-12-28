
#ifndef WEAPON_H
#define WEAPON_H

#include <string>

#include "item.h"
#include "combat/damage.h"
#include "combat/damage_enums.h"
#include "mechanics/dice/diceroll.h"

namespace cforge
{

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
    const DiceRoll& GetDamage() const;
    void SetDamage(const DiceRoll& damage);

    // Rolls the damage dice and wraps the result with this weapon's damage type.
    // A critical hit rolls twice as many dice (the bonus is not doubled).
    DamageInstance RollDamage(bool critical = false) const;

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
    void SetHandRequirement(bool n);
    bool TwoHandsRequired() const;

    //type
    ItemType GetType() const override;

    // Summary and equipping
    std::string GetSummary() const override;
    std::unique_ptr<Item> Clone() const override;
    bool IsEquippable() const override;
    bool EquipTo(Loadout& l, const CharacterStat& s) const override;

private:

    DamageTypes damageType = DamageTypes::BLUDGEONING;
    WeaponCategory category = WeaponCategory::MELEE;
    DiceRoll damage{1, DiceTypes::D4};   // DiceRoll has no default constructor
    int range = 0;
    bool canDualWield = false;
    bool TwoHands = false;
};

} // namespace cforge

#endif // WEAPON_H
