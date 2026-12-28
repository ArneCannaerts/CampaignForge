#include "mechanics/check.h"

#include <algorithm>

#include "character/character.h"
#include "mechanics/dice/dice.h"
#include "mechanics/ruleset/ruleset.h"

namespace cforge
{

StatType StatFor(Skill skill)
{
    switch (skill)
    {
    case Skill::ATHLETICS: return StatType::STRENGTH;
    case Skill::STEALTH: return StatType::DEXTERITY;
    case Skill::INVESTIGATION: return StatType::INTELLIGENCE;
    case Skill::SURVIVAL: return StatType::WISDOM;
    case Skill::PERSUASION:
    case Skill::INTIMIDATION: break;
    }
    return StatType::CHARISMA;
}

bool IsTrained(CharacterClass c, Skill skill)
{
    switch (skill)
    {
    case Skill::ATHLETICS:
        return c == CharacterClass::BARBARIAN || c == CharacterClass::FIGHTER || c == CharacterClass::PALADIN;
    case Skill::STEALTH:
        return c == CharacterClass::ROGUE || c == CharacterClass::MONK || c == CharacterClass::RANGER;
    case Skill::INVESTIGATION:
        return c == CharacterClass::WIZARD || c == CharacterClass::ROGUE || c == CharacterClass::WARLOCK;
    case Skill::SURVIVAL:
        return c == CharacterClass::RANGER || c == CharacterClass::DRUID || c == CharacterClass::BARBARIAN
               || c == CharacterClass::CLERIC;
    case Skill::PERSUASION:
        return c == CharacterClass::BARD || c == CharacterClass::SORCERER || c == CharacterClass::PALADIN
               || c == CharacterClass::CLERIC;
    case Skill::INTIMIDATION:
        return c == CharacterClass::FIGHTER || c == CharacterClass::BARBARIAN || c == CharacterClass::WARLOCK
               || c == CharacterClass::BARD;
    }
    return false;
}

int SkillBonus(const Character& character, Skill skill, const Ruleset& rules)
{
    return rules.StatModifier(character.GetStat(StatFor(skill)))
           + (IsTrained(character.GetCharacterClass(), skill) ? rules.ProficiencyBonus(character.GetLevel()) : 0);
}

Check RollD20(int bonus, Luck luck)
{
    Check check;
    check.roll = Dice::RollDice(DiceTypes::D20);
    if (luck != Luck::NORMAL)
    {
        check.otherRoll = Dice::RollDice(DiceTypes::D20);
        const bool swap = luck == Luck::ADVANTAGE ? check.otherRoll > check.roll : check.otherRoll < check.roll;
        if (swap)
            std::swap(check.roll, check.otherRoll);
    }
    check.total = check.roll + bonus;
    return check;
}

Check RollCheck(int bonus, int needed, Luck luck)
{
    Check check = RollD20(bonus, luck);
    check.needed = needed;
    check.success = check.total >= needed;
    return check;
}

std::string ToString(const Check& check)
{
    const int bonus = check.total - check.roll;
    if (bonus == 0)
        return std::to_string(check.roll);
    return std::to_string(check.roll) + (bonus < 0 ? " - " : " + ") + std::to_string(std::abs(bonus)) + " = "
           + std::to_string(check.total);
}

} // namespace cforge
