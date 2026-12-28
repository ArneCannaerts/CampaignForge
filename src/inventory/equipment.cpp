
#include "equipment.h"
#include <stdexcept>
#include "character/loadout.h"

namespace cforge
{

Equipment::Equipment(ItemID id)
    : Item{id}
{
}

// Category
EquipmentCategory Equipment::GetCategory() const
{
    return category;
}

void Equipment::SetCategory(EquipmentCategory c)
{
    category = c;
}

// Equipment slot
EquipmentSlot Equipment::GetSlot() const
{
    return slot;
}

void Equipment::SetSlot(EquipmentSlot s)
{
    slot = s;
}

// Hand requirements
int Equipment::GetRequiredHands() const
{
    return requiredHands;
}

void Equipment::SetRequiredHands(int amount)
{
    if (amount < 0 || amount > 2)
        throw std::invalid_argument("Required hands must be 0, 1 or 2");

    requiredHands = static_cast<unsigned char>(amount);
}

// Type
ItemType Equipment::GetType() const
{
    return ItemType::EQUIPMENT;
}

std::string Equipment::GetSummary() const
{
    return Item::GetSummary() + "\n" + ToString(category) + " equipment, slot " + ToString(slot)
           + ", needs " + std::to_string(requiredHands) + " hand(s)";
}

bool Equipment::IsEquippable() const
{
    return true;
}

bool Equipment::EquipTo(Loadout& l, const CharacterStat& /*s*/) const
{
    return l.Equip(*this);
}

std::unique_ptr<Item> Equipment::Clone() const
{
    return std::make_unique<Equipment>(*this);
}

} // namespace cforge
