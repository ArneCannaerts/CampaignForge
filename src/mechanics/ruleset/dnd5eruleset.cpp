#include "dnd5eruleset.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include "character/character.h"   // full Character definition (header only forward-declares it)
#include "inventory/weapon.h"
#include "mechanics/dice/dice.h"

namespace cforge
{

//General
std::string DnD5eRuleset::GetName() const
{
    return "D&D 5e";
}

//stats
int DnD5eRuleset::StatModifier(int score) const
{
    // 5e: floor((score - 10) / 2). For scores >= 0 this equals score / 2 - 5,
    // which rounds down correctly: 9 -> -1, 8 -> -1, 1 -> -5, 30 -> +10
    return score / 2 - 5;
}

bool DnD5eRuleset::IsValidStat(int score) const
{
    return score >= 1 && score <= 30;
}

//Leveling
int DnD5eRuleset::MaxLevel() const
{
    return static_cast<int>(XP_TABLE.size());   // 20
}

int DnD5eRuleset::XpForLevel(int level) const
{
    if (level < 1 || level > MaxLevel())
    {
        throw std::out_of_range("Level must be between 1 and " + std::to_string(MaxLevel()));
    }
    return XP_TABLE[level - 1];
}

int DnD5eRuleset::ProficiencyBonus(int level) const
{
    if (level < 1 || level > MaxLevel())
    {
        throw std::out_of_range("Level must be between 1 and " + std::to_string(MaxLevel()));
    }
    // +2 at levels 1-4, +3 at 5-8, +4 at 9-12, +5 at 13-16, +6 at 17-20
    return 2 + (level - 1) / 4;
}

//Challenge
int DnD5eRuleset::XpForChallenge(float cr) const
{
    // XP per challenge rating, from the 5e monster tables
    static const std::map<float, int> XP_BY_CR = {
        {0.0f, 10}, {0.125f, 25}, {0.25f, 50}, {0.5f, 100},
        {1.0f, 200}, {2.0f, 450}, {3.0f, 700}, {4.0f, 1100}, {5.0f, 1800},
        {6.0f, 2300}, {7.0f, 2900}, {8.0f, 3900}, {9.0f, 5000}, {10.0f, 5900},
        {11.0f, 7200}, {12.0f, 8400}, {13.0f, 10000}, {14.0f, 11500}, {15.0f, 13000},
        {16.0f, 15000}, {17.0f, 18000}, {18.0f, 20000}, {19.0f, 22000}, {20.0f, 25000},
        {21.0f, 33000}, {22.0f, 41000}, {23.0f, 50000}, {24.0f, 62000}, {25.0f, 75000},
        {26.0f, 90000}, {27.0f, 105000}, {28.0f, 120000}, {29.0f, 135000}, {30.0f, 155000}
    };

    const auto it = XP_BY_CR.find(cr);
    if (it == XP_BY_CR.end())
    {
        throw std::out_of_range("Not a valid 5e challenge rating");
    }
    return it->second;
}

//Health
int DnD5eRuleset::MaxHealth(const Character& c) const
{
    const int conMod = StatModifier(c.GetStat(StatType::CONSTITUTION));

    // Level 1: full hit die + CON modifier (at least 1)
    const int firstLevel = std::max(1, HitDie(c.GetCharacterClass()) + conMod);

    // Every level after that adds the fixed level-up amount
    return firstLevel + (c.GetLevel() - 1) * LevelUpHealth(c);
}

int DnD5eRuleset::LevelUpHealth(const Character& c) const
{
    const int conMod = StatModifier(c.GetStat(StatType::CONSTITUTION));

    // 5e "fixed" option: average of the hit die rounded up (die / 2 + 1) + CON,
    // and a level-up always gives at least 1 HP
    return std::max(1, HitDie(c.GetCharacterClass()) / 2 + 1 + conMod);
}

//armor
int DnD5eRuleset::ArmorClass(const Character& c) const
{
    // 10 + DEX modifier + the bonus of every worn armor piece (shields included)
    int armorClass = 10 + StatModifier(c.GetStat(StatType::DEXTERITY));

    for (const auto& id : c.GetLoadout().GetArmor())
    {
        if (!id)   // empty slot
            continue;

        const Item* piece = c.GetInventory().GetItem(*id);

        if (piece != nullptr)
            armorClass += piece->GetArmorClassBonus();
    }

    return armorClass;
}

//combat
int DnD5eRuleset::AttackBonus(const Character& attacker, const Weapon& weapon) const
{
    // Melee uses STR, ranged uses DEX and magic uses INT, plus the proficiency bonus
    StatType stat = StatType::STRENGTH;

    switch (weapon.GetCategory())
    {
    case WeaponCategory::MELEE: stat = StatType::STRENGTH; break;
    case WeaponCategory::RANGED: stat = StatType::DEXTERITY; break;
    case WeaponCategory::MAGIC: stat = StatType::INTELLIGENCE; break;
    }

    return StatModifier(attacker.GetStat(stat)) + ProficiencyBonus(attacker.GetLevel());
}

bool DnD5eRuleset::SavingThrow(const Character& c, StatType stat, int dc) const
{
    // d20 + stat modifier must reach the difficulty class
    return Dice::RollDice(DiceTypes::D20) + StatModifier(c.GetStat(stat)) >= dc;
}

//Private helpers
int DnD5eRuleset::HitDie(CharacterClass cls) const
{
    switch (cls)
    {
    case CharacterClass::SORCERER:
    case CharacterClass::WIZARD:    return 6;

    case CharacterClass::BARD:
    case CharacterClass::CLERIC:
    case CharacterClass::DRUID:
    case CharacterClass::MONK:
    case CharacterClass::ROGUE:
    case CharacterClass::WARLOCK:   return 8;

    case CharacterClass::FIGHTER:
    case CharacterClass::PALADIN:
    case CharacterClass::RANGER:    return 10;

    case CharacterClass::BARBARIAN: return 12;
    }
    throw std::invalid_argument("Unknown character class");
}

} // namespace cforge
