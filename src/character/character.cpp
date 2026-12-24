#include "character.h"
#include <algorithm>
#include <set>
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
    // Vereiste 2: useful and correct abstraction (explain why)
    // Abstractie: Character vraagt gewoon aan de ruleset of de waarde geldig is, zonder te weten
    // wat het geldige bereik is (bij D&D 5e 1 tot 30). Een andere ruleset kan een ander bereik
    // hebben zonder dat deze code wijzigt.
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
const Inventory& Character::GetInventory() const
{
    return inventory;
}

const Loadout& Character::GetLoadout() const
{
    return loadout;
}

// The inventory is only reachable through these functions, so removing an item can never leave
// the loadout pointing at an item that is gone.
bool Character::AddItem(std::unique_ptr<Item> i)
{
    return inventory.AddItem(std::move(i));
}

bool Character::AddItem(std::vector<std::unique_ptr<Item>> items)
{
    // All or nothing: check everything first so a bad item doesn't leave half the list added
    std::set<ItemID> newIds;
    for (const auto& item : items)
    {
        if (!item)
            return false;

        const ItemID id = item->GetID();
        if (inventory.GetItem(id) != nullptr || !newIds.insert(id).second)
            return false;   // already in the inventory, or twice in the list
    }

    for (auto& item : items)
        inventory.AddItem(std::move(item));

    return true;
}

void Character::RemoveItem(ItemID id)
{
    loadout.Unequip(id);   // an item that is gone can't stay equipped
    inventory.RemoveItem(id);
}

std::unique_ptr<Item> Character::TakeItem(ItemID id)
{
    loadout.Unequip(id);
    return inventory.TakeItem(id);
}

// Equipment
bool Character::Equip(ItemID id)
{
    const Item* item = inventory.GetItem(id);   // only items in the inventory can be equipped
    if (item == nullptr)
        return false;

    // Polymorphism: the item itself knows which loadout slot system it belongs to
    return item->EquipTo(loadout, stats);
}

bool Character::UnEquip(ItemID id)
{
    return loadout.Unequip(id);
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

// Vereiste 3: useful and correct encapsulation (explain why)
// Encapsulatie: health wordt enkel via deze setter gewijzigd. Negatieve waarden geven een
// exception en de waarde wordt begrensd op maxHealth, zodat health nooit ongeldig kan zijn.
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

int Character::TakeDamage(const DamageInstance& damage)
{
    if (damage.amount<1)
    {
        throw std::invalid_argument("amount can't be 0 or below");
    }
    characterinfo.health = std::max(characterinfo.health - damage.amount, 0);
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

bool Character::CanLevelUp(const Ruleset& rules) const
{
    // Already at the cap: never ask the ruleset for a level that doesn't exist
    // Vereiste 5: useful and correct polymorphism (explain why)
    // Polymorfisme: 'rules' is een Ruleset-referentie, maar tijdens het uitvoeren wordt
    // MaxLevel()/XpForLevel() van de echte ruleset (bv. DnD5eRuleset) aangeroepen. Character
    // werkt zo met eender welke ruleset zonder aanpassing.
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

void Character::GainXP(int xp)
{
    if (!IsValidValue(xp))
    {
        throw std::invalid_argument("XP gained can't be negative");
    }

    characterinfo.xp += xp;
}

bool Character::IsComplete() const
{
    return characterinfo.name != "" && characterinfo.maxHealth > 0 && race != CharacterRace::UNSET && characterclass != CharacterClass::UNSET;
}
// Pure virtual, but with a body: the subclasses call Character::GetSummary() for the shared part
// and add their own details.
std::string Character::GetSummary() const
{
    return characterinfo.name + " (level " + std::to_string(characterinfo.level) + "), health "
           + std::to_string(characterinfo.health) + "/" + std::to_string(characterinfo.maxHealth);
}
