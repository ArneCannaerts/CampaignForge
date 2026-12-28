
#ifndef CHARACTER_H
#define CHARACTER_H

#include <QObject>
#include <map>
#include <string>

#include "character_enums.h"
#include "characterstat.h"
#include "inventory/inventory.h"
#include "combat/damage.h"
#include "loadout.h"

namespace cforge
{

class Ruleset;   // forward declaration: only used by reference

struct CharacterInfo
{
    std::string name = "";
    int age = 0;
    std::string icon = "";   // see Item::SetIcon

    int level = 1;
    int xp = 0;

    int health = 0;
    int maxHealth = 0;
};

// Vereiste 7: useful and correct base class
// Character is de basisklasse voor PlayerCharacter, NPC en Enemy. Gedeelde data (stats,
// inventory, health, level, XP) en de bijhorende validatie staan hier eenmalig, zodat de
// subklassen ze niet moeten herhalen.
class Character : public QObject
{
    Q_OBJECT

public:
    explicit Character(QObject *parent = nullptr);

    // Stats
    int GetStat(StatType stat) const;
    void SetStat(StatType stat, int value, const Ruleset& rules);       // value must be valid for the ruleset
    void ChangeStat(StatType stat, int amount, const Ruleset& rules);   // amount may be negative

    // Race
    CharacterRace GetRace() const;
    void SetRace(CharacterRace race);

    // Class
    CharacterClass GetCharacterClass() const;
    void SetCharacterClass(CharacterClass characterClass);

    // Inventory
    const Inventory& GetInventory() const;
    const Loadout& GetLoadout() const;
    void SetMaxWeight(float w);   // how much the inventory may carry (not negative)

    bool AddItem(std::unique_ptr<Item> i);
    bool AddItem(std::vector<std::unique_ptr<Item>> i);
    void RemoveItem(ItemID i);
    std::unique_ptr<Item> TakeItem(ItemID id);

    // Gives this character its own copy of everything the other one carries and has equipped
    void CopyBelongings(const Character& other);

    // Adds a copy with its own ID, so a character can have the same item twice. Returns that ID.
    ItemID AddCopy(const Item& item);

    // Uses an item on this character, and removes it when it is used up
    void UseItem(ItemID id, const Ruleset& rules);

    bool Equip(ItemID id);
    bool UnEquip(ItemID id);

    // Info
    // Read-only: changes go through the validated setters below
    const CharacterInfo& GetInfo() const;
    void SetName(const std::string& name);   // must not be empty
    void SetAge(int age);                    // not negative
    void SetIcon(const std::string& icon);
    virtual std::string GetSummary() const = 0;

    // Health
    int GetHealth() const;
    void SetHealth(int h);          // clamped to max health
    int GetMaxHealth() const;
    void SetMaxHealth(int h);       // also clamps current health
    int Heal(int amount);           // returns health after healing
    virtual int TakeDamage(const DamageInstance& damage);   // returns health after damage
    bool IsAlive() const;           // true while health > 0

    // Class abilities that were used since the last rest (see combat/ability.h)
    int GetUses(const std::string& ability) const;
    void SetUses(const std::string& ability, int uses);
    const std::map<std::string, int>& GetAllUses() const;
    void Rest();   // back to full health, and every ability can be used again

    // Level and XP
    // No setters on purpose: level and XP only change through GainXP and LevelUp.
    // Loading a character = GainXP(savedXp), then LevelUp until it returns false.
    int GetLevel() const;
    bool CanLevelUp(const Ruleset& rules) const;   // enough XP and below the max level
    bool LevelUp(const Ruleset& rules);            // one level per call; false if not allowed

    int GetXP() const;
    void GainXP(int xp);

    // Hostility
    virtual bool IsHostileTo(const Character& other) const = 0;

    virtual bool IsComplete() const;

    // Experience in a fight
    // Vereiste 9: useful and correct virtual function
    // Standaard doet een character niets: Enemy geeft XP als hij sneuvelt en PlayerCharacter
    // ontvangt XP. Zo moet Encounter het exacte type niet kennen (geen dynamic_cast).
    virtual int GetXpReward(const Ruleset& rules) const;   // XP this character is worth when defeated
    virtual bool EarnsXp() const;                          // true if it collects XP after a fight

    // Default false; only Enemy answers true. Lets Enemy::IsHostileTo recognise other enemies
    // without a dynamic_cast.
    virtual bool IsEnemy() const;

signals:

    void HealthChanged(int h, int mh);
    void InventoryChanged();
    void LoadoutChanged();

protected:

    int CalculateDamage(const DamageInstance& d) const;

private:
    // Vereiste 3: useful and correct encapsulation (explain why)
    // Alle data is private. Van buitenaf kan je enkel via getters/setters aan een Character, en
    // die controleren eerst of de waarde geldig is. Zo kan een Character nooit in een ongeldige
    // toestand komen.
    CharacterRace race = CharacterRace::UNSET;
    CharacterClass characterclass = CharacterClass::UNSET;
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition: een Character heeft een CharacterStat, een Inventory en een
    // CharacterInfo als lidvariabelen (by value). Ze zijn deel van het Character en bestaan niet
    // zonder: wordt het Character verwijderd, dan verdwijnen ze mee.
    CharacterStat stats;
    Inventory inventory;
    CharacterInfo characterinfo;
    Loadout loadout;
    std::map<std::string, int> usedAbilities;
};

} // namespace cforge

#endif // CHARACTER_H
