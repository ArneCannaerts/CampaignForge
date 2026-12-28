
#include "armor.h"
#include <stdexcept>
#include "character/loadout.h"

namespace cforge
{

Armor::Armor(ItemID id)
    : Item{id}
{
}

// Resistance
void Armor::SetResistance(DamageTypes type, float amount)
{
    // Fraction of the damage that is blocked: 0.0 = none, 0.5 = half (5e resistance), 1.0 = all
    if (amount < 0.0f || amount > 1.0f)
        throw std::invalid_argument("Resistance must be between 0 and 1");

    resistance[type] = amount;
}

void Armor::RemoveResistance(DamageTypes type)
{
    resistance.erase(type);
}

float Armor::GetResistance(DamageTypes type) const
{
    auto it = resistance.find(type);

    if (it == resistance.end())
        return 0.0f;

    return it->second;
}

const std::unordered_map<DamageTypes, float>& Armor::GetResistances() const
{
    return resistance;
}

// Armor class
int Armor::GetArmorClassBonus() const
{
    return armorClassBonus;
}

void Armor::SetArmorClassBonus(int bonus)
{
    if (bonus < 0)
        throw std::invalid_argument("An armor class bonus can't be negative");

    armorClassBonus = bonus;
}

// Armor slot
ArmorSlot Armor::GetSlot() const
{
    return slot;
}

void Armor::SetSlot(ArmorSlot s)
{
    slot = s;
}

// Armor category
ArmorCategory Armor::GetCategory() const
{
    return category;
}

void Armor::SetCategory(ArmorCategory c)
{
    category = c;
}

// Requirements
void Armor::SetRequirement(StatType stat, int amount)
{
    // 0 would mean "no requirement": use RemoveRequirement for that
    if (amount < 1)
        throw std::invalid_argument("A stat requirement must be at least 1");

    requirements[stat] = amount;
}

void Armor::RemoveRequirement(StatType stat)
{
    requirements.erase(stat);
}

int Armor::GetRequirement(StatType stat) const
{
    auto it = requirements.find(stat);

    if (it == requirements.end())
        return 0;

    return it->second;
}

const std::unordered_map<StatType, int>& Armor::GetRequirements() const
{
    return requirements;
}

bool Armor::MeetsRequirements(const CharacterStat& stats) const
{
    for (const auto& requirement : requirements)
    {
        if (stats.GetStat(requirement.first) < requirement.second)
            return false;
    }

    return true;
}

// Type
ItemType Armor::GetType() const
{
    return ItemType::ARMOR;
}

std::string Armor::GetSummary() const
{
    std::string summary = Item::GetSummary() + "\n" + ToString(category) + " armor for the "
                          + ToString(slot) + " slot, armor class +" + std::to_string(armorClassBonus);

    for (const auto& [type, amount] : resistance)
        summary += ", " + ToString(type) + " resistance " + std::to_string(static_cast<int>(amount * 100)) + "%";

    if (!requirements.empty())
        summary += ", " + std::to_string(requirements.size()) + " stat requirement(s)";

    return summary;
}

bool Armor::IsEquippable() const
{
    return true;
}

bool Armor::EquipTo(Loadout& l, const CharacterStat& s) const
{
    return l.Equip(*this, s);   // the loadout checks the stat requirements
}

std::unique_ptr<Item> Armor::Clone() const
{
    return std::make_unique<Armor>(*this);
}

} // namespace cforge
