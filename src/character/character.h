
#ifndef CHARACTER_H
#define CHARACTER_H

#include <QObject>
#include "character_enums.h"
#include "characterstat.h"
#include "inventory/inventory.h"

struct CharacterInfo
{
    std::string name = "";
    int age = 0;

    int level = 0;
    int xp = 0;

    int health = 0;
    int maxHealth = 0;

    bool isAlive = true;
};

class Character : public QObject
{
    Q_OBJECT

public:
    explicit Character(QObject *parent = nullptr);

    // Stats
    int GetStat(CharacterStats stat) const;
    void SetStat(CharacterStats stat, int value);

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
    CharacterInfo& GetInfo();
    const CharacterInfo& GetInfo() const;

    //Health
    int GetHealth() const;  //returns health
    void SetHealth(int h);
    int GetMaxHealth() const;  //returns health
    void SetMaxHealth(int h);
    int Heal(int amount);   //returns health after healing
    int DamageCharacter(int amount);
    bool IsAlive() const;

    // Level and XP
    int GetLevel() const;
    void SetLevel(int l);
    int GetXP() const;
    void SetXP(int xp);

private:
    CharacterRace race;
    CharacterClass characterclass;
    CharacterStat stats;
    Inventory inventory;
    CharacterInfo characterinfo;
};

#endif // CHARACTER_H
