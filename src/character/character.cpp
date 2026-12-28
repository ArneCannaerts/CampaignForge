#include "character.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include "mechanics/ruleset/ruleset.h"

namespace cforge
{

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
int Character::GetStat(StatType stat) const
{
    return stats.GetStat(stat);
}

void Character::SetStat(StatType stat, int value, const Ruleset& rules)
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

void Character::ChangeStat(StatType stat, int amount, const Ruleset& rules)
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
void Character::SetMaxWeight(float w)
{
    inventory.SetMaxWeight(w);   // throws if negative
    emit InventoryChanged();
}

bool Character::AddItem(std::unique_ptr<Item> i)
{
    const bool added = inventory.AddItem(std::move(i));
    if (added)
        emit InventoryChanged();

    return added;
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

    if (!items.empty())
        emit InventoryChanged();

    return true;
}

void Character::RemoveItem(ItemID id)
{
    if (inventory.GetItem(id) == nullptr)   // nothing to remove
        return;

    const bool wasEquipped = loadout.Unequip(id);   // an item that is gone can't stay equipped
    inventory.RemoveItem(id);

    if (wasEquipped)
        emit LoadoutChanged();
    emit InventoryChanged();
}

std::unique_ptr<Item> Character::TakeItem(ItemID id)
{
    const bool wasEquipped = loadout.Unequip(id);
    std::unique_ptr<Item> item = inventory.TakeItem(id);

    if (wasEquipped)
        emit LoadoutChanged();
    if (item)
        emit InventoryChanged();

    return item;
}

void Character::CopyBelongings(const Character& other)
{
    inventory = other.inventory;
    loadout = other.loadout;   // the items keep their IDs, so this still fits
    emit InventoryChanged();
    emit LoadoutChanged();
}

ItemID Character::AddCopy(const Item& item)
{
    const ItemID id = inventory.NextItemID();
    AddItem(item.CloneWithID(id));
    return id;
}

void Character::UseItem(ItemID id, const Ruleset& rules)
{
    Item* item = inventory.GetItem(id);
    if (item == nullptr)
        return;

    // Vereiste 28: useful usage of "this" (if the code does not work without it)
    // Het item moet weten op wie het gebruikt wordt. Character geeft zichzelf mee met *this, zonder
    // this zou een potion het character dat ze drinkt niet kunnen genezen.
    item->Use(*this, rules);
    if (item->IsConsumed())
        RemoveItem(id);
}

// Equipment
bool Character::Equip(ItemID id)
{
    const Item* item = inventory.GetItem(id);   // only items in the inventory can be equipped
    if (item == nullptr)
        return false;

    // Polymorphism: the item itself knows which loadout slot system it belongs to
    const bool equipped = item->EquipTo(loadout, stats);
    if (equipped)
        emit LoadoutChanged();

    return equipped;
}

bool Character::UnEquip(ItemID id)
{
    const bool removed = loadout.Unequip(id);
    if (removed)
        emit LoadoutChanged();

    return removed;
}

// Info
const CharacterInfo& Character::GetInfo() const
{
    return characterinfo;
}

void Character::SetName(const std::string& name)
{
    if (name.empty())
        throw std::invalid_argument("A character needs a name");

    characterinfo.name = name;
}

void Character::SetAge(int age)
{
    if (age < 0)
        throw std::invalid_argument("Age can't be negative");

    characterinfo.age = age;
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
    const int oldHealth = characterinfo.health;
    characterinfo.health = std::min(h, characterinfo.maxHealth);

    if (characterinfo.health != oldHealth)
        emit HealthChanged(characterinfo.health, characterinfo.maxHealth);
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
    const int oldMax = characterinfo.maxHealth;
    const int oldHealth = characterinfo.health;

    characterinfo.maxHealth = h;
    if (characterinfo.health > characterinfo.maxHealth)
    {
        characterinfo.health = characterinfo.maxHealth;
    }

    if (characterinfo.maxHealth != oldMax || characterinfo.health != oldHealth)
        emit HealthChanged(characterinfo.health, characterinfo.maxHealth);
}

int Character::Heal(int amount)
{
    if (amount<1)
    {
        throw std::invalid_argument("amount can't be 0 or below");
    }
    const int oldHealth = characterinfo.health;
    characterinfo.health += amount;
    if (characterinfo.health >= characterinfo.maxHealth)
    {
        characterinfo.health = characterinfo.maxHealth;
    }

    if (characterinfo.health != oldHealth)
        emit HealthChanged(characterinfo.health, characterinfo.maxHealth);

    return characterinfo.health;
}    //returns health after healing

int Character::TakeDamage(const DamageInstance& damage)
{
    if (damage.amount<1)
    {
        throw std::invalid_argument("amount can't be 0 or below");
    }
    const int amount = CalculateDamage(damage);
    if (amount < 1)   // armor blocked everything
        return characterinfo.health;

    const int oldHealth = characterinfo.health;
    characterinfo.health = std::max(characterinfo.health - amount, 0);

    if (characterinfo.health != oldHealth)
        emit HealthChanged(characterinfo.health, characterinfo.maxHealth);

    return characterinfo.health;
}

// Damage that is left after the equipped armor has resisted the damage type.
// Resistances are fractions (0.5 = half), added together and capped at 100%.
int Character::CalculateDamage(const DamageInstance& d) const
{
    if (d.type == DamageTypes::TRUE_DAMAGE)   // ignores armor
        return d.amount;

    float resistance = 0.0f;
    for (const std::optional<ItemID>& id : loadout.GetArmor())
    {
        if (!id)
            continue;

        const Item* piece = inventory.GetItem(*id);
        if (piece != nullptr)
            resistance += piece->GetResistance(d.type);
    }
    resistance = std::min(resistance, 1.0f);

    const int blocked = static_cast<int>(std::floor(d.amount * resistance));
    return d.amount - blocked;   // always at least 1 unless the resistance is 100%
}

bool Character::IsAlive() const
{
    return characterinfo.health > 0;
}

// Abilities
int Character::GetUses(const std::string& ability) const
{
    const auto it = usedAbilities.find(ability);
    return it == usedAbilities.end() ? 0 : it->second;
}

void Character::SetUses(const std::string& ability, int uses)
{
    if (!IsValidValue(uses))
        throw std::invalid_argument("An ability can't be used less than 0 times");

    usedAbilities[ability] = uses;
}

const std::map<std::string, int>& Character::GetAllUses() const
{
    return usedAbilities;
}

void Character::Rest()
{
    usedAbilities.clear();
    SetHealth(characterinfo.maxHealth);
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

    if (healthGain != 0)
        emit HealthChanged(characterinfo.health, characterinfo.maxHealth);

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

int Character::GetXpReward(const Ruleset& /*rules*/) const
{
    return 0;   // only enemies are worth XP
}

bool Character::EarnsXp() const
{
    return false;   // only player characters collect XP
}

bool Character::IsEnemy() const
{
    return false;
}

void Character::SetIcon(const std::string& icon)
{
    characterinfo.icon = icon;
}

} // namespace cforge
