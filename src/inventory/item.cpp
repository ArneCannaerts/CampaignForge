#include "item.h"
#include <stdexcept>

Item::Item(ItemID id)
    : id{id}
{
}

void Item::Use(Character& /*target*/, const Ruleset& /*rules*/)
{
}

bool Item::IsEquippable() const
{
    return false;
}

std::string Item::GetSummary() const
{
    return name + " (weight " + std::to_string(weight) + ", value " + std::to_string(value) + "): "
           + description;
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
