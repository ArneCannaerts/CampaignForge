#ifndef CUSTOMRULESET_H
#define CUSTOMRULESET_H

#include <map>
#include <set>
#include <string>
#include <vector>

#include "ruleset.h"
#include "character/character_enums.h"
#include "mechanics/dice/dice.h"

namespace cforge
{

// Everything a creator can change about the rules. The values here are those of D&D 5e.
struct CustomRules
{
    std::string name = "Custom rules";
    int maxStat = 20;           // how high a player can raise a stat (20 to 30)
    int averageStat = 10;       // the stat that gives +0
    int pointsPerModifier = 2;  // every so many points above or below it is +1 or -1
    std::vector<int> levelXp = {0, 300, 900, 2700, 6500, 14000, 23000, 34000, 48000, 64000,
                                85000, 100000, 120000, 140000, 165000, 195000, 225000, 265000, 305000, 355000};
    int proficiency = 2;        // added to attacks at level 1
    int proficiencyEvery = 4;   // +1 every so many levels
    std::map<CharacterClass, int> hitDie;   // a class that isn't in the list keeps its 5e die
    int baseArmorClass = 10;
    StatType meleeStat = StatType::STRENGTH;
    StatType rangedStat = StatType::DEXTERITY;
    StatType magicStat = StatType::INTELLIGENCE;
    int criticalFrom = 20;      // this roll or higher always hits and is critical
    int missUpTo = 1;           // this roll or lower always misses
    DiceTypes initiativeDie = DiceTypes::D20;
    int enemyXpPercent = 100;   // of the XP that 5e gives for a challenge rating
    // Own abilities. One with the same name as a standard ability of that class replaces it.
    std::map<CharacterClass, std::vector<Ability>> abilities;
    std::map<CharacterClass, std::set<std::string>> removedAbilities;   // standard ones that the class doesn't get
};

int DefaultHitDie(CharacterClass characterClass);

// Rules made by the creator of a custom campaign
class CustomRuleset final : public Ruleset
{
public:
    explicit CustomRuleset(const CustomRules& rules);   // throws std::invalid_argument if a value can't work
    const CustomRules& GetRules() const;

    std::string GetName() const override;
    int StatModifier(int score) const override;
    bool IsValidStat(int score) const override;
    int StatCap() const override;
    std::vector<Ability> Abilities(CharacterClass characterClass, int level) const override;
    int MaxLevel() const override;
    int XpForLevel(int level) const override;
    int ProficiencyBonus(int level) const override;
    int XpForChallenge(float cr) const override;
    int MaxHealth(const Character& c) const override;
    int LevelUpHealth(const Character& c) const override;
    int ArmorClass(const Character& c) const override;
    int AttackBonus(const Character& attacker, const Weapon& weapon) const override;
    bool SavingThrow(const Character& c, StatType stat, int dc) const override;
    bool IsCriticalHit(int naturalRoll) const override;
    bool AttackHits(int naturalRoll, int attackBonus, int targetArmorClass) const override;
    int RollInitiative(const Character& c) const override;

private:
    int HitDie(CharacterClass characterClass) const;

    CustomRules rules;
};

} // namespace cforge

#endif // CUSTOMRULESET_H
