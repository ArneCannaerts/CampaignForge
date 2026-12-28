// Vereiste 13: correct protections (for header files)
// Elke header heeft een include guard. Item.h wordt door veel bestanden ingesloten (wapens, armor,
// inventory, campaign), zonder guard zou de klasse Item dubbel gedefinieerd worden.
#ifndef ITEM_H
#define ITEM_H
#include <memory>
#include <string>

#include "combat/damage_enums.h"

namespace cforge
{

using ItemID = int;

class Character;   // forward declarations: Use() only takes references
class Ruleset;
class Loadout;
class CharacterStat;

enum class ItemType
{
    WEAPON,
    ARMOR,
    CONSUMABLE,
    EQUIPMENT,
    MATERIAL,
    QUEST_ITEM,
    MISC
};

inline std::string ToString(ItemType value)
{
    switch (value)
    {
    case ItemType::WEAPON: return "Weapon";
    case ItemType::ARMOR: return "Armor";
    case ItemType::CONSUMABLE: return "Consumable";
    case ItemType::EQUIPMENT: return "Equipment";
    case ItemType::MATERIAL: return "Material";
    case ItemType::QUEST_ITEM: return "Quest item";
    case ItemType::MISC: return "Misc";
    }
    return "Unknown";
}

// Vereiste 7: useful and correct base class
// Item is de basisklasse van Weapon, Armor, Consumable, Material en Equipment. Naam,
// beschrijving, gewicht, waarde en ID zitten hier eenmalig, zodat elk itemtype ze erft en
// Inventory alle items op dezelfde manier kan behandelen.
class Item
{
public:
    explicit Item(ItemID id);
    // Vereiste 10: no mistake in object-oriented programming
    // Virtuele destructor: Inventory bewaart items als unique_ptr<Item>. Bij het verwijderen moet
    // de destructor van de echte afgeleide klasse (bv. Weapon) uitgevoerd worden, anders is er
    // een lek of ongedefinieerd gedrag.
    virtual ~Item() = default;

    // Vereiste 9: useful and correct virtual function
    // Virtuele functie met een lege standaardimplementatie: een Material of Weapon doet bij
    // gebruik niets, maar Consumable overschrijft ze (verlaagt het aantal uses).
    virtual void Use(Character& target, const Ruleset& rules);
    virtual bool IsConsumed() const;   // true when it is used up and should disappear

    void SetName(const std::string& n);
    const std::string& GetName() const;

    void SetDesc(const std::string& d);
    const std::string& GetDesc() const;

    // The name of a picture in assets/icons ("dagger") or an uploaded one ("uploads/me.png"). Empty = the standard one.
    void SetIcon(const std::string& i);
    const std::string& GetIcon() const;

    void SetWeight(float w);
    float GetWeight() const;

    void SetValue(float v);
    float GetValue() const;

    // Default false: Weapon, Armor and Equipment override it to return true.
    virtual bool IsEquippable() const;
    virtual bool EquipTo(Loadout& l, const CharacterStat& s) const;

    // Vereiste 8: useful and correct abstract base class
    // Pure virtuele functie: hierdoor is Item abstract en kan je geen 'zomaar een Item' maken.
    // Elk concreet itemtype moet zelf zeggen wat voor type het is, en Item zelf heeft geen
    // betekenisvolle standaardwaarde.
    virtual ItemType GetType() const = 0;

    virtual float GetResistance(DamageTypes t) const;

    // Default 0: only armor adds to the armor class. Virtual so the ruleset can add up the worn
    // pieces without a dynamic_cast.
    virtual int GetArmorClassBonus() const;

    ItemID GetID() const;

    virtual std::string GetSummary() const;

    // Makes a copy of the real type (Weapon, Armor, ...). Every character gets its own copy of an item.
    virtual std::unique_ptr<Item> Clone() const = 0;
    std::unique_ptr<Item> CloneWithID(ItemID newId) const;   // so one inventory can hold it twice

// Vereiste 3: useful and correct encapsulation (explain why)
// Encapsulatie: naam, gewicht, waarde en ID zijn private. Het ID wordt enkel in de constructor
// gezet (het is de sleutel in de Inventory-map en mag niet veranderen) en gewicht/waarde gaan
// enkel via setters die ongeldige waarden weigeren.
private:
    std::string name;
    std::string description;
    std::string icon;
    float weight = 0.0f;
    float value = 0.0f;
    ItemID id;   // set by the constructor, only a new copy can get another one
};

} // namespace cforge

#endif // ITEM_H
