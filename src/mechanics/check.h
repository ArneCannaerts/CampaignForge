#ifndef CHECK_H
#define CHECK_H

#include <string>

#include "character/character_enums.h"
#include "character/characterstat.h"

namespace cforge
{

// What you can be good at outside a fight. Every skill belongs to one of the six stats.
enum class Skill
{
    ATHLETICS,
    STEALTH,
    INVESTIGATION,
    SURVIVAL,
    PERSUASION,
    INTIMIDATION
};

inline std::string ToString(Skill value)
{
    switch (value)
    {
    case Skill::ATHLETICS: return "Athletics";
    case Skill::STEALTH: return "Stealth";
    case Skill::INVESTIGATION: return "Investigation";
    case Skill::SURVIVAL: return "Survival";
    case Skill::PERSUASION: return "Persuasion";
    case Skill::INTIMIDATION: return "Intimidation";
    }
    return "Unknown";
}

StatType StatFor(Skill skill);
bool IsTrained(CharacterClass characterClass, Skill skill);   // then the proficiency bonus counts too

class Character;
class Ruleset;
int SkillBonus(const Character& character, Skill skill, const Ruleset& rules);

// A d20 against a number that has to be reached: a skill check or a saving throw
struct Check
{
    int roll = 0;        // the die that counts
    int otherRoll = 0;   // the second die with advantage or disadvantage, otherwise 0
    int total = 0;       // with the bonus
    int needed = 0;
    bool success = false;
};

enum class Luck
{
    NORMAL,
    ADVANTAGE,      // two dice, the highest counts
    DISADVANTAGE    // two dice, the lowest counts
};

// Only rolls the dice, 'needed' stays 0
Check RollD20(int bonus, Luck luck = Luck::NORMAL);
Check RollCheck(int bonus, int needed, Luck luck = Luck::NORMAL);

// For example "14 + 5 = 19"
std::string ToString(const Check& check);

} // namespace cforge

#endif // CHECK_H
