
#ifndef EQUIPMENT_H
#define EQUIPMENT_H

#include "item.h"
#include "inventory_enums.h"

namespace cforge
{

class Equipment : public Item
{
public:
    explicit Equipment(ItemID id);

    // Type
    ItemType GetType() const override;

    // Summary and equipping
    std::string GetSummary() const override;
    std::unique_ptr<Item> Clone() const override;
    bool IsEquippable() const override;

    // Category
    EquipmentCategory GetCategory() const;
    void SetCategory(EquipmentCategory category);

    // Equipment slot
    EquipmentSlot GetSlot() const;
    void SetSlot(EquipmentSlot slot);

    // Equip
    bool EquipTo(Loadout& l, const CharacterStat& s) const override;

    // Hand requirements
    int GetRequiredHands() const;
    void SetRequiredHands(int amount);

private:
    EquipmentCategory category = EquipmentCategory::OTHER;
    EquipmentSlot slot = EquipmentSlot::NONE;
    // Vereiste 37: 2 useful unsigned chars or other better usage of memory efficient type
    // Altijd 0, 1 of 2 (SetRequiredHands() controleert dat), dus een byte is genoeg.
    unsigned char requiredHands = 0;
};

} // namespace cforge

#endif // EQUIPMENT_H
