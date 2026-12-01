
#ifndef CHARACTER_H
#define CHARACTER_H

#include <QObject>
#include <string>
#include "character_enums.h"
#include "characterstat.h"
#include "inventory/inventory.h"

class Ruleset;   // forward declaration: only used by reference

struct CharacterInfo
{
    std::string name = "";
    int age = 0;

    int level = 1;
    int xp = 0;

    int health = 0;
    int maxHealth = 0;
};

class Character : public QObject
{
    Q_OBJECT

public:
    explicit Character(QObject *parent = nullptr);

    // Stats
    int GetStat(CharacterStats stat) const;
    void SetStat(CharacterStats stat, int value, const Ruleset& rules);       // value must be valid for the ruleset
    void ChangeStat(CharacterStats stat, int amount, const Ruleset& rules);   // amount may be negative

    // Race
    CharacterRace GetRace() const;
    void SetRace(CharacterRace race);

    // Class
    CharacterClass GetCharacterClass() const;
    void SetCharacterClass(CharacterClass characterClass);

    // Inventory
    Inventory& GetInventory();
    const Inventory& GetInventory() const;

    // Info
    // Read-only: changes go through the validated setters below
    const CharacterInfo& GetInfo() const;

    // Health
    int GetHealth() const;
    void SetHealth(int h);          // clamped to max health
    int GetMaxHealth() const;
    void SetMaxHealth(int h);       // also clamps current health
    int Heal(int amount);           // returns health after healing
    int DamageCharacter(int amount); // returns health after damage
    bool IsAlive() const;           // true while health > 0

    // Level and XP
    // No setters on purpose: level and XP only change through GainXP and LevelUp.
    // Loading a character = GainXP(savedXp), then LevelUp until it returns false.
    int GetLevel() const;
    bool CanLevelUp(const Ruleset& rules) const;   // enough XP and below the max level
    bool LevelUp(const Ruleset& rules);            // one level per call; false if not allowed

    int GetXP() const;
    void GainXP(int xp);

private:
    CharacterRace race = CharacterRace::HUMAN;
    CharacterClass characterclass = CharacterClass::WIZARD;
    CharacterStat stats;
    Inventory inventory;
    CharacterInfo characterinfo;
};

#endif // CHARACTER_H
