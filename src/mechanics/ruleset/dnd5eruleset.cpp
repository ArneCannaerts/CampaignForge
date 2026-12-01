#include "dnd5eruleset.h"

#include <algorithm>
#include <stdexcept>
#include "character/character.h"   // full Character definition (header only forward-declares it)

// ---------------------------------------------------------------------
// General
// ---------------------------------------------------------------------
std::string DnD5eRuleset::GetName() const
{
    return "D&D 5e";
}

// ---------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------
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

// ---------------------------------------------------------------------
// Levelling
// ---------------------------------------------------------------------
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

// ---------------------------------------------------------------------
// Health
// ---------------------------------------------------------------------
int DnD5eRuleset::MaxHealth(const Character& c) const
{
    const int conMod = StatModifier(c.GetStat(CharacterStats::CONSTITUTION));

    // Level 1: full hit die + CON modifier (at least 1)
    const int firstLevel = std::max(1, HitDie(c.GetCharacterClass()) + conMod);

    // Every level after that adds the fixed level-up amount
    return firstLevel + (c.GetLevel() - 1) * LevelUpHealth(c);
}

int DnD5eRuleset::LevelUpHealth(const Character& c) const
{
    const int conMod = StatModifier(c.GetStat(CharacterStats::CONSTITUTION));

    // 5e "fixed" option: average of the hit die rounded up (die / 2 + 1) + CON,
    // and a level-up always gives at least 1 HP
    return std::max(1, HitDie(c.GetCharacterClass()) / 2 + 1 + conMod);
}

// ---------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------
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