#ifndef RULESET_H
#define RULESET_H

#include <string>

#include "character/characterstat.h"

class Character;   // forward declaration: we only use references

// Abstract interface: "the rules of the game".
// Concrete rulesets (DnD5eRuleset, CustomRuleset) implement it.
class Ruleset
{
public:
    virtual ~Ruleset() = default;

    virtual std::string GetName() const = 0;

    // Stats
    virtual int  StatModifier(int score) const = 0;
    virtual bool IsValidStat(int score) const = 0;

    // Levelling
    virtual int MaxLevel() const = 0;
    virtual int XpForLevel(int level) const = 0;
    virtual int ProficiencyBonus(int level) const = 0;

    // Health
    virtual int MaxHealth(const Character& c) const = 0;
    virtual int LevelUpHealth(const Character& c) const = 0;

    //Armor
    virtual int ArmorClass(const Character& c) const = 0;

    //Rolling
    virtual int RollInitiative(const Character& c) const;
};

#endif // RULESET_H