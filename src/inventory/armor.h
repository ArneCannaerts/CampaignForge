
#ifndef ARMOR_H
#define ARMOR_H

#include "item.h"
#include "inventory_enums.h"
#include "combat/damage_enums.h"
#include "character/characterstat.h"
#include <unordered_map>

namespace cforge
{

class Armor : public Item
{
public:
    explicit Armor(ItemID id);

    // Type
    ItemType GetType() const override;

    // Summary and equipping
    std::string GetSummary() const override;
    std::unique_ptr<Item> Clone() const override;
    bool IsEquippable() const override;

    // Resistance
    void SetResistance(DamageTypes type, float amount);
    void RemoveResistance(DamageTypes type);
    float GetResistance(DamageTypes type) const override;
    const std::unordered_map<DamageTypes, float>& GetResistances() const;

    // Armor class: how much this piece adds to the wearer's armor class
    int GetArmorClassBonus() const override;
    void SetArmorClassBonus(int bonus);

    // Armor slot
    ArmorSlot GetSlot() const;
    void SetSlot(ArmorSlot slot);

    // Armor category
    ArmorCategory GetCategory() const;
    void SetCategory(ArmorCategory category);

    // Requirements
    void SetRequirement(StatType stat, int amount);
    void RemoveRequirement(StatType stat);
    int GetRequirement(StatType stat) const;
    const std::unordered_map<StatType, int>& GetRequirements() const;
    bool MeetsRequirements(const CharacterStat& stats) const;

    //equip
    bool EquipTo(Loadout& l, const CharacterStat& s) const override;

private:
    std::unordered_map<DamageTypes, float> resistance;
    int armorClassBonus = 0;
    ArmorSlot slot = ArmorSlot::CHEST;
    ArmorCategory category = ArmorCategory::LIGHT;
    std::unordered_map<StatType, int> requirements;
};

} // namespace cforge

#endif // ARMOR_H
