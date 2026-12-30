#ifndef ABILITY_H
#define ABILITY_H

#include <string>
#include <vector>

#include "character/character_enums.h"
#include "character/characterstat.h"
#include "combat/damage_enums.h"
#include "mechanics/dice/diceroll.h"

namespace cforge
{

// How an ability works
enum class AbilityKind
{
    SPELL_ATTACK,   // d20 against the armor class
    SAVE,           // the target rolls a saving throw, half damage if it succeeds
    ALWAYS_HITS,
    WEAPON,         // an attack with the weapon in hand, with extra damage
    HEAL,
    CONDITION,      // only gives a condition
    EXTRA_ACTION
};

inline std::string ToString(AbilityKind value)
{
    switch (value)
    {
    case AbilityKind::SPELL_ATTACK: return "Attack roll";
    case AbilityKind::SAVE: return "Saving throw";
    case AbilityKind::ALWAYS_HITS: return "Always hits";
    case AbilityKind::WEAPON: return "Weapon attack with extra damage";
    case AbilityKind::HEAL: return "Heals";
    case AbilityKind::CONDITION: return "Gives a condition";
    case AbilityKind::EXTRA_ACTION: return "Extra action";
    }
    return "Unknown";
}

enum class AbilityTarget
{
    ENEMY,
    ALL_ENEMIES,
    ALLY,   // or yourself
    ALLIES,
    SELF
};

inline std::string ToString(AbilityTarget value)
{
    switch (value)
    {
    case AbilityTarget::ENEMY: return "An enemy";
    case AbilityTarget::ALL_ENEMIES: return "All enemies";
    case AbilityTarget::ALLY: return "A friend or yourself";
    case AbilityTarget::ALLIES: return "All friends";
    case AbilityTarget::SELF: return "Yourself";
    }
    return "Unknown";
}

// Something that is going on with a fighter
enum class Condition
{
    NONE,
    // The whole fight
    RAGING,       // hits harder, half damage from weapons
    MARKING,      // 1d6 extra damage with every hit
    BLESSED,      // 1d4 extra on every attack roll
    // Until the next attack
    ADVANTAGE,    // rolls two dice, the highest counts
    DISTRACTED,   // rolls two dice, the lowest counts
    INSPIRED,     // 1d6 extra on the attack roll
    // Until the fighter's next turn
    DODGING,      // attacks against this fighter have disadvantage
    SHIELDED,     // 5 extra armor class
    RECKLESS      // attacks against this fighter have advantage
};

inline std::string ToString(Condition value)
{
    switch (value)
    {
    case Condition::NONE: return "";
    case Condition::RAGING: return "Raging";
    case Condition::MARKING: return "Hunting";
    case Condition::BLESSED: return "Blessed";
    case Condition::ADVANTAGE: return "Advantage";
    case Condition::DISTRACTED: return "Distracted";
    case Condition::INSPIRED: return "Inspired";
    case Condition::DODGING: return "Dodging";
    case Condition::SHIELDED: return "Shielded";
    case Condition::RECKLESS: return "Reckless";
    }
    return "Unknown";
}

// Something a class can do in a fight, such as a spell. Plain data: Encounter does the work.
struct Ability
{
    std::string name;
    std::string description;
    int level = 1;            // from which level you have it
    int uses = 0;             // how often until the next rest, 0 = no limit
    bool isBonus = false;     // a bonus action: you can still attack in the same turn
    AbilityKind kind = AbilityKind::CONDITION;
    AbilityTarget target = AbilityTarget::SELF;
    DiceRoll dice{1, DiceTypes::D4};   // damage or healing
    DamageTypes damageType = DamageTypes::FORCE;
    StatType stat = StatType::STRENGTH;   // the stat of the user, for the attack roll or how hard the save is
    StatType saveStat = StatType::DEXTERITY;
    Condition condition = Condition::NONE;   // for the target, or for the user of a weapon attack
    int hits = 1;
};

// Everything a class can do at this level, a simple version of the 5e rules
std::vector<Ability> ClassAbilities(CharacterClass characterClass, int level);

void ScaleWithLevel(Ability& ability, int level);   // ClassAbilities does this already

int MaxUses(const Ability& ability, int level);   // a bit more often at higher levels, 0 = no limit

} // namespace cforge

#endif // ABILITY_H
