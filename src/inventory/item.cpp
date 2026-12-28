#include "item.h"
#include <sstream>
#include <stdexcept>

namespace cforge
{

// Vereiste 22: at least 2 parameterized constructors
// Elk item krijgt bij het aanmaken zijn ID. Dat is de sleutel in de Inventory, dus een item zonder
// ID mag niet bestaan.
Item::Item(ItemID id)
    : id{id}
{
}

void Item::Use(Character& /*target*/, const Ruleset& /*rules*/)
{
}

bool Item::IsConsumed() const
{
    return false;
}

std::unique_ptr<Item> Item::CloneWithID(ItemID newId) const
{
    std::unique_ptr<Item> copy = Clone();
    copy->id = newId;
    return copy;
}

bool Item::IsEquippable() const
{
    return false;
}

std::string Item::GetSummary() const
{
    std::ostringstream summary;   // writes 1.5 instead of the 1.500000 of std::to_string
    summary << name << " (weight " << weight << ", value " << value << ")";
    if (!description.empty())
        summary << ": " << description;
    return summary.str();
}

void Item::SetName(const std::string& n)
{
    name = n;
}

const std::string& Item::GetName() const
{
    return name;
}

void Item::SetDesc(const std::string& d)
{
    description = d;
}

const std::string& Item::GetDesc() const
{
    return description;
}

// Vereiste 3: useful and correct encapsulation (explain why)
// Encapsulatie: de setter beschermt de invariant 'gewicht is nooit negatief'. Niemand kan het
// private gewicht rechtstreeks aanpassen en zo de regel omzeilen.
void Item::SetWeight(float w)
{
    if (w < 0.0f)
        throw std::invalid_argument("Weight can't be negative");

    weight = w;
}

float Item::GetWeight() const
{
    return weight;
}

void Item::SetValue(float v)
{
    if (v < 0.0f)
        throw std::invalid_argument("Value can't be negative");

    value = v;
}

float Item::GetValue() const
{
    return value;
}

ItemID Item::GetID() const
{
    return id;
}
bool Item::EquipTo(Loadout& /*loadout*/, const CharacterStat& /*stats*/) const
{
    return false;   // most items (materials, consumables) can't be equipped
}

float Item::GetResistance(DamageTypes /*type*/) const
{
    return 0.0f;   // only armor resists damage
}

int Item::GetArmorClassBonus() const
{
    return 0;   // only armor protects
}

void Item::SetIcon(const std::string& i)
{
    icon = i;
}

const std::string& Item::GetIcon() const
{
    return icon;
}

} // namespace cforge
