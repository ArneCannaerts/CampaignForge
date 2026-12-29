#include "character/loadout.h"
#include <algorithm>
#include "inventory/armor.h"
#include "inventory/equipment.h"
#include "inventory/weapon.h"

namespace cforge
{

// Equip
bool Loadout::Equip(const Weapon& weapon)
{
    if (IsEquipped(weapon.GetID()))
        return false;

    const int hands = weapon.TwoHandsRequired() ? 2 : 1;
    if (!HasFreeHands(hands))
        return false;

    // A second weapon is only allowed when both weapons can be dual wielded
    for (const HandUse& other : handItems)
    {
        if (other.isWeapon && !(other.canDualWield && weapon.CanDualWield()))
            return false;
    }

    handItems.push_back({weapon.GetID(), hands, true, weapon.CanDualWield()});
    return true;
}

bool Loadout::Equip(const Armor& piece, const CharacterStat& stats)
{
    if (IsEquipped(piece.GetID()))
        return false;

    if (armor.count(piece.GetSlot()) > 0)   // slot already taken
        return false;

    if (!piece.MeetsRequirements(stats))
        return false;

    // A shield is held, so it needs a free hand
    const bool isShield = piece.GetSlot() == ArmorSlot::SHIELD;
    if (isShield)
    {
        if (!HasFreeHands(1))
            return false;
        handItems.push_back({piece.GetID(), 1, false, false});
    }

    armor[piece.GetSlot()] = piece.GetID();
    return true;
}

bool Loadout::Equip(const Equipment& gear)
{
    if (IsEquipped(gear.GetID()))
        return false;

    if (gear.GetSlot() == EquipmentSlot::NONE && gear.GetRequiredHands() == 0)   // can't be worn or held
        return false;

    if (equipment.count(gear.GetSlot()) > 0)   // slot already taken
        return false;

    const int hands = gear.GetRequiredHands();
    if (hands > 0)
    {
        if (!HasFreeHands(hands))
            return false;
        handItems.push_back({gear.GetID(), hands, false, false});
    }

    equipment[gear.GetSlot()] = gear.GetID();
    return true;
}

// Unequip
bool Loadout::Unequip(ItemID id)
{
    bool removed = false;

    for (auto it = armor.begin(); it != armor.end();)
    {
        if (it->second == id)
        {
            it = armor.erase(it);
            removed = true;
        }
        else
            ++it;
    }

    for (auto it = equipment.begin(); it != equipment.end();)
    {
        if (it->second == id)
        {
            it = equipment.erase(it);
            removed = true;
        }
        else
            ++it;
    }

    // Vereiste 49: useful usage of a lambda function
    // De lambda onthoudt het id en zegt voor elk item in de handen of het dat item is, zodat
    // remove_if precies het uitgeruste wapen of schild weghaalt.
    const auto handsEnd = std::remove_if(handItems.begin(), handItems.end(),
                                         [id](const HandUse& h) { return h.id == id; });
    if (handsEnd != handItems.end())
        removed = true;
    handItems.erase(handsEnd, handItems.end());

    return removed;
}

// Queries
bool Loadout::IsEquipped(ItemID id) const
{
    for (const auto& [slot, itemId] : armor)
        if (itemId == id)
            return true;

    for (const auto& [slot, itemId] : equipment)
        if (itemId == id)
            return true;

    return std::any_of(handItems.begin(), handItems.end(),
                       [id](const HandUse& h) { return h.id == id; });
}

std::optional<ItemID> Loadout::GetArmor(ArmorSlot slot) const
{
    auto it = armor.find(slot);
    if (it == armor.end())
        return std::nullopt;

    return it->second;
}

std::optional<ItemID> Loadout::GetEquipment(EquipmentSlot slot) const
{
    auto it = equipment.find(slot);
    if (it == equipment.end())
        return std::nullopt;

    return it->second;
}

std::vector<std::optional<ItemID>> Loadout::GetArmor() const
{
    // One entry for every armor slot, in enum order; empty when nothing is worn there
    const ArmorSlot allSlots[] = {ArmorSlot::HEAD, ArmorSlot::CHEST, ArmorSlot::LEGS,
                                  ArmorSlot::HANDS, ArmorSlot::FEET, ArmorSlot::SHIELD};

    std::vector<std::optional<ItemID>> worn;
    for (ArmorSlot slot : allSlots)
        worn.push_back(GetArmor(slot));

    return worn;
}

std::vector<ItemID> Loadout::GetWeapons() const
{
    std::vector<ItemID> weapons;
    for (const HandUse& h : handItems)
    {
        if (h.isWeapon)
            weapons.push_back(h.id);
    }
    return weapons;
}

int Loadout::HandsUsed() const
{
    int total = 0;
    for (const HandUse& h : handItems)
        total += h.hands;

    return total;
}

bool Loadout::HasFreeHands(int hands) const
{
    return HandsUsed() + hands <= MAX_HANDS;
}

} // namespace cforge
