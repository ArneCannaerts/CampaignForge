#include "character.h"
#include <algorithm>
#include <stdexcept>
#include "mechanics/ruleset/ruleset.h"

// Private helpers: the anonymous namespace makes them visible in this file only
namespace
{
bool IsValidValue(int v)
{
    return v >= 0;
}
}

Character::Character(QObject *parent)
    : QObject(parent)
{
}

// Stats
int Character::GetStat(CharacterStats stat) const
{
    return stats.GetStat(stat);
}

void Character::SetStat(CharacterStats stat, int value, const Ruleset& rules)
{
    if (!rules.IsValidStat(value))      // the ruleset decides what's allowed...
    {
        throw std::invalid_argument("Stat value is outside the ruleset's range");
    }
    stats.SetStat(stat, value);         // ...the character does the change
}

void Character::ChangeStat(CharacterStats stat, int amount, const Ruleset& rules)
{
    SetStat(stat, stats.GetStat(stat) + amount, rules);   // same check as SetStat
}

// Race
CharacterRace Character::GetRace() const
{
    return race;
}

void Character::SetRace(CharacterRace r)
{
    race = r;
}

// Class
CharacterClass Character::GetCharacterClass() const
{
    return characterclass;
}

void Character::SetCharacterClass(CharacterClass c)
{
    characterclass = c;
}

// Inventory
Inventory& Character::GetInventory()
{
    return inventory;
}

const Inventory& Character::GetInventory() const
{
    return inventory;
}

// Info
const CharacterInfo& Character::GetInfo() const
{
    return characterinfo;
}

// Health
int Character::GetHealth() const
{
    return characterinfo.health;
}

void Character::SetHealth(int h)
{
    if (!IsValidValue(h))
    {
        throw std::invalid_argument("health cannot be negative");
    }
    characterinfo.health = std::min(h, characterinfo.maxHealth);
}

int Character::GetMaxHealth() const
{
    return characterinfo.maxHealth;
}

void Character::SetMaxHealth(int h)
{
    if (!IsValidValue(h))
    {
        throw std::invalid_argument("max health cannot be negative");
    }
    characterinfo.maxHealth = h;
    if (characterinfo.health > characterinfo.maxHealth)
    {
        characterinfo.health = characterinfo.maxHealth;
    }
}

int Character::Heal(int amount)
{
    if (amount<1)
    {
        throw std::invalid_argument("amount can't be 0 or below");
    }
    characterinfo.health += amount;
    if (characterinfo.health >= characterinfo.maxHealth)
    {
        characterinfo.health = characterinfo.maxHealth;
    }
    return characterinfo.health;
}    //returns health after healing

int Character::DamageCharacter(int amount)
{
    if (amount<1)
    {
        throw std::invalid_argument("amount can't be 0 or below");
    }
    characterinfo.health = std::max(characterinfo.health - amount, 0);
    return characterinfo.health;
}

bool Character::IsAlive() const
{
    return characterinfo.health > 0;
}

// Level and XP
int Character::GetLevel() const
{
    return characterinfo.level;
}

void Character::SetLevel(int l)
{
    if (l < 1)
    {
        throw std::invalid_argument("Level can't be below 1");
    }

    characterinfo.level = l;
}

bool Character::CanLevelUp(const Ruleset& rules) const
{
    // Already at the cap: never ask the ruleset for a level that doesn't exist
    if (characterinfo.level >= rules.MaxLevel())
    {
        return false;
    }
    // XP is a running total, compare it with the threshold of the NEXT level
    return characterinfo.xp >= rules.XpForLevel(characterinfo.level + 1);
}

bool Character::LevelUp(const Ruleset& rules)
{
    if (!CanLevelUp(rules))
    {
        return false;
    }

    const int healthGain = rules.LevelUpHealth(*this);

    characterinfo.level += 1;                 // XP stays: it's a running total
    characterinfo.maxHealth += healthGain;
    characterinfo.health += healthGain;       // the new HP comes with the level

    return true;
}

int Character::GetXP() const
{
    return characterinfo.xp;
}

void Character::SetXP(int xp)
{
    if (!IsValidValue(xp))
    {
        throw std::invalid_argument("XP can't be negative");
    }

    characterinfo.xp = xp;
}

void Character::GainXP(int xp)
{
    if (!IsValidValue(xp))
    {
        throw std::invalid_argument("XP gained can't be negative");
    }

    characterinfo.xp += xp;
}
