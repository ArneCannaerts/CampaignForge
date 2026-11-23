#include "character.h"
#include <stdexcept>


Character::Character(QObject *parent)
    : QObject(parent)
{
}

// Stats
int Character::GetStat(CharacterStats stat) const
{
    return stats.getStat(stat);
}

void Character::SetStat(CharacterStats stat, int value)
{
    stats.setStat(stat, value);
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

CharacterInfo& Character::GetInfo()
{
    return characterinfo;
}
const CharacterInfo& Character::GetInfo() const
{
    return characterinfo;
}

int Character::GetHealth() const
{
    return characterinfo.health;
}    //returns health

void Character::SetHealth(int h)
{
    if (h<0)
    {
        throw std::invalid_argument("health cannot be negative");
    }
    characterinfo.health = h;
}

int Character::GetMaxHealth() const
{
    return characterinfo.maxHealth;
}

void Character::SetMaxHealth(int h)
{
    if (h<0)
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
    characterinfo.health -= amount;
    if (characterinfo.health <= 0)
    {
        characterinfo.health = 0;
        characterinfo.isAlive = false;
    }
    return characterinfo.health;
}

bool Character::IsAlive() const
{
    return characterinfo.isAlive;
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

int Character::GetXP() const
{
    return characterinfo.xp;
}

void Character::SetXP(int xp)
{
    if (xp < 0)
    {
        throw std::invalid_argument("XP can't be negative");
    }

    characterinfo.xp = xp;
}