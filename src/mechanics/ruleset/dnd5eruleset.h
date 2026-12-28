#ifndef DND5ERULESET_H
#define DND5ERULESET_H

#include <array>
#include "ruleset.h"
#include "character/character_enums.h"   // CharacterClass

namespace cforge
{

// The standard D&D 5th edition rules.
// Vereiste 4: useful and correct inheritance (explain why)
// DnD5eRuleset erft van Ruleset en vult alle pure virtuele functies in met de D&D 5e regels.
// 'final' voorkomt dat iemand hier nog verder van erft.
class DnD5eRuleset final : public Ruleset
{
public:
    std::string GetName() const override;

    // Stats
    int  StatModifier(int score) const override;
    bool IsValidStat(int score) const override;

    // Levelling
    int MaxLevel() const override;
    int XpForLevel(int level) const override;
    int ProficiencyBonus(int level) const override;

    // Challenge
    int XpForChallenge(float cr) const override;

    // Health
    int MaxHealth(const Character& c) const override;
    int LevelUpHealth(const Character& c) const override;

    //Armor
    int ArmorClass(const Character& c) const override;

    //Combat
    int AttackBonus(const Character& attacker, const Weapon& weapon) const override;
    bool SavingThrow(const Character& c, StatType stat, int dc) const override;

private:
    // Size of the die rolled for HP, per class (e.g. wizard 6, barbarian 12)
    int HitDie(CharacterClass cls) const;

    // Total XP needed to reach each level: XP_TABLE[level - 1]
    static constexpr std::array<int, 20> XP_TABLE = {
        0, 300, 900, 2700, 6500, 14000, 23000, 34000, 48000, 64000,
        85000, 100000, 120000, 140000, 165000, 195000, 225000, 265000, 305000, 355000
    };
};

} // namespace cforge

#endif // DND5ERULESET_H
