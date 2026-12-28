#ifndef LOADOUT_H
#define LOADOUT_H

#include <map>
#include <optional>
#include <vector>
#include "inventory/item.h"
#include "inventory/inventory_enums.h"

namespace cforge
{

// forward declarations: the loadout only reads these items, it never owns them
class Weapon;
class Armor;
class Equipment;
class CharacterStat;

// What a character currently wears and holds. The items themselves stay in the character's
// Inventory: the loadout only remembers their ItemID, so it can never point to an item that has
// been removed. Every Equip function returns true when the item was equipped and false when it
// could not be (already equipped, slot taken, requirements not met or not enough free hands).
class Loadout
{
public:
    static constexpr int MAX_HANDS = 2;

    Loadout() = default;

    // Vereiste 5: useful and correct polymorphism (explain why)
    // Item::EquipTo() kiest via een virtuele functie welke van deze drie overloads er nodig is,
    // zodat Character::Equip() een item kan uitrusten zonder het exacte type te kennen en zonder
    // dynamic_cast.
    bool Equip(const Weapon& weapon);
    bool Equip(const Armor& armor, const CharacterStat& stats);
    bool Equip(const Equipment& equipment);

    bool Unequip(ItemID id);   // false if the item was not equipped
    bool IsEquipped(ItemID id) const;

    std::optional<ItemID> GetArmor(ArmorSlot slot) const;
    std::vector<std::optional<ItemID>> GetArmor() const;
    std::optional<ItemID> GetEquipment(EquipmentSlot slot) const;
    std::vector<ItemID> GetWeapons() const;   // the equipped weapons (they have no slot, only hands)
    int HandsUsed() const;

// Vereiste 3: useful and correct encapsulation (explain why)
// Encapsulatie: de slots en handen zijn private. Enkel de Equip-functies kunnen ze wijzigen, en
// die controleren eerst de regels (een item per slot, maximaal twee handen, vereisten van de
// armor). Zo kan een Loadout nooit in een ongeldige toestand komen.
private:
    struct HandUse
    {
        ItemID id;
        int hands;
        bool isWeapon;
        bool canDualWield;
    };

    bool HasFreeHands(int hands) const;

    // Armor and equipment have separate slot systems, so a chestplate and a backpack never
    // compete for the same slot.
    std::map<ArmorSlot, ItemID> armor;
    std::map<EquipmentSlot, ItemID> equipment;
    std::vector<HandUse> handItems;   // weapons, shields and equipment that need hands
};

} // namespace cforge

#endif // LOADOUT_H
