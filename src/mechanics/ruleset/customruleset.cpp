#include "mechanics/ruleset/customruleset.h"

#include <algorithm>
#include <stdexcept>

#include "character/character.h"
#include "inventory/weapon.h"
#include "mechanics/ruleset/dnd5eruleset.h"

namespace cforge
{

int DefaultHitDie(CharacterClass characterClass)
{
    switch (characterClass)
    {
    case CharacterClass::SORCERER:
    case CharacterClass::WIZARD: return 6;
    case CharacterClass::FIGHTER:
    case CharacterClass::PALADIN:
    case CharacterClass::RANGER: return 10;
    case CharacterClass::BARBARIAN: return 12;
    default: return 8;
    }
}

CustomRuleset::CustomRuleset(const CustomRules& values)
    : rules(values)
{
    auto check = [](bool ok, const char* message)
    {
        if (!ok)
            throw std::invalid_argument(message);
    };
    check(!rules.name.empty(), "The rules need a name");
    check(rules.maxStat >= 20 && rules.maxStat <= 30, "The highest stat is between 20 and 30");
    check(rules.pointsPerModifier >= 1, "A modifier needs at least 1 point");
    check(rules.levelXp.size() >= 2 && rules.levelXp.size() <= 100, "Give between 2 and 100 levels");
    check(rules.levelXp.front() == 0, "Level 1 needs 0 XP");
    for (std::size_t i = 1; i < rules.levelXp.size(); i++)
        check(rules.levelXp[i] > rules.levelXp[i - 1], "Every level needs more XP than the one before");
    check(rules.proficiency >= 0 && rules.proficiencyEvery >= 1, "The proficiency bonus is not possible");
    for (const auto& [characterClass, die] : rules.hitDie)
        check(die >= 1 && die <= 100, "A hit die has 1 to 100 sides");
    check(rules.missUpTo >= 0 && rules.criticalFrom <= 21 && rules.missUpTo < rules.criticalFrom,
          "Missing has to be a lower roll than a critical hit");
    check(rules.enemyXpPercent >= 0, "Enemy XP can't be negative");
    for (const auto& [characterClass, own] : rules.abilities)
    {
        for (const Ability& a : own)
            check(!a.name.empty() && a.level >= 1 && a.uses >= 0 && a.hits >= 1, "An ability needs a name, a level and at least 1 hit");
    }
}

const CustomRules& CustomRuleset::GetRules() const
{
    return rules;
}

std::vector<Ability> CustomRuleset::Abilities(CharacterClass characterClass, int level) const
{
    std::vector<Ability> result = ClassAbilities(characterClass, level);
    const auto removed = rules.removedAbilities.find(characterClass);
    if (removed != rules.removedAbilities.end())
        result.erase(std::remove_if(result.begin(), result.end(),
                                    [&](const Ability& a) { return removed->second.count(a.name) > 0; }),
                     result.end());
    const auto own = rules.abilities.find(characterClass);
    if (own == rules.abilities.end())
        return result;
    for (Ability ability : own->second)
    {
        if (ability.level > level)
            continue;
        ScaleWithLevel(ability, level);
        const auto same = std::find_if(result.begin(), result.end(),
                                       [&](const Ability& a) { return a.name == ability.name; });
        if (same != result.end())
            *same = ability;
        else
            result.push_back(ability);
    }
    return result;
}

std::string CustomRuleset::GetName() const
{
    return rules.name;
}

int CustomRuleset::StatModifier(int score) const
{
    const int above = score - rules.averageStat;
    const int step = rules.pointsPerModifier;
    return above >= 0 ? above / step : -((-above + step - 1) / step);   // rounds down, also below zero
}

bool CustomRuleset::IsValidStat(int score) const
{
    return score >= 1 && score <= 30;
}

int CustomRuleset::StatCap() const
{
    return rules.maxStat;
}

int CustomRuleset::MaxLevel() const
{
    return static_cast<int>(rules.levelXp.size());
}

int CustomRuleset::XpForLevel(int level) const
{
    if (level < 1 || level > MaxLevel())
        throw std::out_of_range("Level must be between 1 and " + std::to_string(MaxLevel()));
    return rules.levelXp[level - 1];
}

int CustomRuleset::ProficiencyBonus(int level) const
{
    if (level < 1 || level > MaxLevel())
        throw std::out_of_range("Level must be between 1 and " + std::to_string(MaxLevel()));
    return rules.proficiency + (level - 1) / rules.proficiencyEvery;
}

int CustomRuleset::XpForChallenge(float cr) const
{
    return DnD5eRuleset().XpForChallenge(cr) * rules.enemyXpPercent / 100;
}

int CustomRuleset::HitDie(CharacterClass characterClass) const
{
    const auto found = rules.hitDie.find(characterClass);
    return found != rules.hitDie.end() ? found->second : DefaultHitDie(characterClass);
}

int CustomRuleset::MaxHealth(const Character& c) const
{
    const int first = std::max(1, HitDie(c.GetCharacterClass()) + StatModifier(c.GetStat(StatType::CONSTITUTION)));
    return first + (c.GetLevel() - 1) * LevelUpHealth(c);
}

int CustomRuleset::LevelUpHealth(const Character& c) const
{
    return std::max(1, HitDie(c.GetCharacterClass()) / 2 + 1 + StatModifier(c.GetStat(StatType::CONSTITUTION)));
}

int CustomRuleset::ArmorClass(const Character& c) const
{
    // what 5e gives for the worn armor, with this base and this modifier
    const DnD5eRuleset usual;
    const int dexterity = c.GetStat(StatType::DEXTERITY);
    return usual.ArmorClass(c) - 10 - usual.StatModifier(dexterity) + rules.baseArmorClass + StatModifier(dexterity);
}

int CustomRuleset::AttackBonus(const Character& attacker, const Weapon& weapon) const
{
    StatType stat = rules.meleeStat;
    if (weapon.GetCategory() == WeaponCategory::RANGED)
        stat = rules.rangedStat;
    else if (weapon.GetCategory() == WeaponCategory::MAGIC)
        stat = rules.magicStat;
    return StatModifier(attacker.GetStat(stat)) + ProficiencyBonus(attacker.GetLevel());
}

bool CustomRuleset::SavingThrow(const Character& c, StatType stat, int dc) const
{
    return Dice::RollDice(DiceTypes::D20) + StatModifier(c.GetStat(stat)) >= dc;
}

bool CustomRuleset::IsCriticalHit(int naturalRoll) const
{
    return naturalRoll >= rules.criticalFrom;
}

bool CustomRuleset::AttackHits(int naturalRoll, int attackBonus, int targetArmorClass) const
{
    if (IsCriticalHit(naturalRoll))
        return true;
    if (naturalRoll <= rules.missUpTo)
        return false;
    return naturalRoll + attackBonus >= targetArmorClass;
}

int CustomRuleset::RollInitiative(const Character& c) const
{
    return Dice::RollDice(rules.initiativeDie) + StatModifier(c.GetStat(StatType::DEXTERITY));
}

} // namespace cforge
