#include "content/defaultoptions.h"

#include <algorithm>
#include <stdexcept>

#include "effect/healeffect.h"
#include "inventory/armor.h"
#include "inventory/consumable.h"
#include "inventory/equipment.h"
#include "inventory/material.h"
#include "inventory/weapon.h"

namespace cforge
{

// The lists below hold the numbers of the 5e rules: weight in pounds, value in gold pieces.

struct WeaponOption
{
    const char* name;
    DiceRoll damage;
    DamageTypes damageType;
    WeaponCategory category;
    int range;
    bool twoHands;
    bool dualWield;
    float weight;
    float value;
};

static const std::vector<WeaponOption> WEAPONS = {
    {"Dagger",       {1, DiceTypes::D4},  DamageTypes::PIERCING,    WeaponCategory::MELEE,  5,   false, true,  1,  2},
    {"Shortsword",   {1, DiceTypes::D6},  DamageTypes::PIERCING,    WeaponCategory::MELEE,  5,   false, true,  2,  10},
    {"Longsword",    {1, DiceTypes::D8},  DamageTypes::SLASHING,    WeaponCategory::MELEE,  5,   false, false, 3,  15},
    {"Greatsword",   {2, DiceTypes::D6},  DamageTypes::SLASHING,    WeaponCategory::MELEE,  5,   true,  false, 6,  50},
    {"Greataxe",     {1, DiceTypes::D12}, DamageTypes::SLASHING,    WeaponCategory::MELEE,  5,   true,  false, 7,  30},
    {"Mace",         {1, DiceTypes::D6},  DamageTypes::BLUDGEONING, WeaponCategory::MELEE,  5,   false, false, 4,  5},
    {"Shortbow",     {1, DiceTypes::D6},  DamageTypes::PIERCING,    WeaponCategory::RANGED, 80,  true,  false, 2,  25},
    {"Longbow",      {1, DiceTypes::D8},  DamageTypes::PIERCING,    WeaponCategory::RANGED, 150, true,  false, 2,  50},
    {"Fire wand",    {1, DiceTypes::D10}, DamageTypes::FIRE,        WeaponCategory::MAGIC,  120, false, false, 1,  100},
    {"Spear",        {1, DiceTypes::D6},  DamageTypes::PIERCING,    WeaponCategory::MELEE,  5,   false, false, 3,  1},
    {"Battleaxe",    {1, DiceTypes::D8},  DamageTypes::SLASHING,    WeaponCategory::MELEE,  5,   false, false, 4,  10},
    {"Warhammer",    {1, DiceTypes::D8},  DamageTypes::BLUDGEONING, WeaponCategory::MELEE,  5,   false, false, 2,  15},
    {"Rapier",       {1, DiceTypes::D8},  DamageTypes::PIERCING,    WeaponCategory::MELEE,  5,   false, false, 2,  25},
    {"Light crossbow", {1, DiceTypes::D8}, DamageTypes::PIERCING,   WeaponCategory::RANGED, 80,  true,  false, 5,  25},
    {"Frost wand",   {1, DiceTypes::D10}, DamageTypes::COLD,        WeaponCategory::MAGIC,  120, false, false, 1,  120},
    {"Storm staff",  {2, DiceTypes::D8},  DamageTypes::LIGHTNING,   WeaponCategory::MAGIC,  120, true,  false, 4,  400},
    {"Moonsteel sword", {1, DiceTypes::D8, 2}, DamageTypes::SLASHING, WeaponCategory::MELEE, 5,  false, false, 2,  500},
};

struct ArmorOption
{
    const char* name;
    int armorClassBonus;   // on top of the base armor class of 10
    ArmorSlot slot;
    ArmorCategory category;
    int strength;          // needed to wear it, 0 = no requirement
    float weight;
    float value;
};

static const std::vector<ArmorOption> ARMORS = {
    {"Leather armor", 1, ArmorSlot::CHEST,  ArmorCategory::LIGHT,  0,  10, 10},
    {"Chain shirt",   3, ArmorSlot::CHEST,  ArmorCategory::MEDIUM, 0,  20, 50},
    {"Chain mail",    6, ArmorSlot::CHEST,  ArmorCategory::HEAVY,  13, 55, 75},
    {"Plate armor",   8, ArmorSlot::CHEST,  ArmorCategory::HEAVY,  15, 65, 1500},
    {"Shield",        2, ArmorSlot::SHIELD, ArmorCategory::SHIELD, 0,  6,  10},
    {"Studded leather", 2, ArmorSlot::CHEST, ArmorCategory::LIGHT, 0,  13, 45},
    {"Elven chain",   5, ArmorSlot::CHEST,  ArmorCategory::LIGHT,  0,  10, 800},
};

struct PotionOption
{
    const char* name;
    DiceRoll healing;
    float value;
};

static const std::vector<PotionOption> POTIONS = {
    {"Potion of healing",         {2, DiceTypes::D4, 2}, 50},
    {"Potion of greater healing", {4, DiceTypes::D4, 4}, 150},
    {"Potion of superior healing", {8, DiceTypes::D4, 8}, 450},
    {"Healing herbs",             {1, DiceTypes::D4},     10},
};

struct EquipmentOption
{
    const char* name;
    EquipmentCategory category;
    EquipmentSlot slot;
    int hands;
    float weight;
    float value;
};

static const std::vector<EquipmentOption> EQUIPMENT = {
    {"Backpack",       EquipmentCategory::CONTAINER,    EquipmentSlot::BACK, 0, 5, 2},
    {"Torch",          EquipmentCategory::LIGHT_SOURCE, EquipmentSlot::NONE, 1, 1, 0.01f},
    {"Thieves' tools", EquipmentCategory::TOOLKIT,      EquipmentSlot::BELT, 0, 1, 25},
};

struct MaterialOption
{
    const char* name;
    MaterialCategory category;
    MaterialRarity rarity;
    float weight;
    float value;
};

static const std::vector<MaterialOption> MATERIALS = {
    {"Iron ingot", MaterialCategory::METAL,    MaterialRarity::COMMON,   1, 0.1f},
    {"Gold ingot", MaterialCategory::METAL,    MaterialRarity::RARE,     1, 50},
    {"Ruby",       MaterialCategory::GEMSTONE, MaterialRarity::EPIC,     0, 500},
    {"Wood",       MaterialCategory::WOOD,     MaterialRarity::COMMON,   2, 5},
    {"Leather",    MaterialCategory::LEATHER,  MaterialRarity::COMMON,   2, 10},
    {"Wild herbs", MaterialCategory::HERB,     MaterialRarity::COMMON,   0.5f, 15},
};

std::vector<std::string> DefaultItemNames(ItemType type)
{
    std::vector<std::string> names;
    auto addNames = [&names](const auto& options)
    {
        for (const auto& o : options)
            names.push_back(o.name);
    };
    switch (type)
    {
    case ItemType::WEAPON: addNames(WEAPONS); break;
    case ItemType::ARMOR: addNames(ARMORS); break;
    case ItemType::CONSUMABLE: addNames(POTIONS); break;
    case ItemType::EQUIPMENT: addNames(EQUIPMENT); break;
    case ItemType::MATERIAL: addNames(MATERIALS); break;
    case ItemType::QUEST_ITEM:
    case ItemType::MISC: break;   // there are none
    }
    std::sort(names.begin(), names.end());
    return names;
}

// Looks the name up in one list after the other and makes the right kind of item
static std::unique_ptr<Item> MakeItem(const std::string& name, ItemID id)
{
    for (const WeaponOption& o : WEAPONS)
    {
        if (name != o.name)
            continue;
        auto weapon = std::make_unique<Weapon>(id);
        weapon->SetDamage(o.damage);
        weapon->SetDamageType(o.damageType);
        weapon->SetCategory(o.category);
        weapon->SetRange(o.range);
        weapon->SetHandRequirement(o.twoHands);
        weapon->SetCanDualWield(o.dualWield);
        weapon->SetWeight(o.weight);
        weapon->SetValue(o.value);
        return weapon;
    }
    for (const ArmorOption& o : ARMORS)
    {
        if (name != o.name)
            continue;
        auto armor = std::make_unique<Armor>(id);
        armor->SetArmorClassBonus(o.armorClassBonus);
        armor->SetSlot(o.slot);
        armor->SetCategory(o.category);
        if (o.strength > 0)
            armor->SetRequirement(StatType::STRENGTH, o.strength);
        armor->SetWeight(o.weight);
        armor->SetValue(o.value);
        return armor;
    }
    for (const PotionOption& o : POTIONS)
    {
        if (name != o.name)
            continue;
        auto potion = std::make_unique<Consumable>(id);
        potion->AddEffect(std::make_unique<HealEffect>(o.healing));
        potion->SetWeight(0.5f);
        potion->SetValue(o.value);
        return potion;
    }
    for (const EquipmentOption& o : EQUIPMENT)
    {
        if (name != o.name)
            continue;
        auto equipment = std::make_unique<Equipment>(id);
        equipment->SetCategory(o.category);
        equipment->SetSlot(o.slot);
        equipment->SetRequiredHands(o.hands);
        equipment->SetWeight(o.weight);
        equipment->SetValue(o.value);
        return equipment;
    }
    for (const MaterialOption& o : MATERIALS)
    {
        if (name != o.name)
            continue;
        auto material = std::make_unique<Material>(id);
        material->SetCategory(o.category);
        material->SetRarity(o.rarity);
        material->SetWeight(o.weight);
        material->SetValue(o.value);
        return material;
    }
    throw std::invalid_argument("Unknown item: " + name);
}

std::unique_ptr<Item> CreateDefaultItem(const std::string& name, ItemID id)
{
    std::unique_ptr<Item> item = MakeItem(name, id);
    item->SetName(name);
    return item;
}

const std::vector<DefaultEnemy>& DefaultEnemies()
{
    // Name, race, class, challenge rating, health, STR, DEX, INT and weapon, based on the 5e rules
    static const std::vector<DefaultEnemy> enemies = {
        {"Bandit",         CharacterRace::HUMAN,    CharacterClass::ROGUE,     0.125f, 11, 11, 12, 10, "Shortsword"},
        {"Cultist",        CharacterRace::HUMAN,    CharacterClass::CLERIC,    0.125f, 9, 11, 12, 10, "Dagger"},
        {"Drow",           CharacterRace::ELF,      CharacterClass::RANGER,    0.25f,  13, 10, 14, 11, "Shortsword"},
        {"Orc",            CharacterRace::HALF_ORC, CharacterClass::BARBARIAN, 0.5f,   15, 16, 12, 7, "Greataxe"},
        {"Thug",           CharacterRace::HUMAN,    CharacterClass::FIGHTER,   0.5f,   32, 15, 11, 10, "Mace"},
        {"Duergar",        CharacterRace::DWARF,    CharacterClass::FIGHTER,   1.0f,   26, 14, 11, 11, "Mace"},
        {"Bandit captain", CharacterRace::HUMAN,    CharacterClass::ROGUE,     2.0f,   65, 15, 16, 14, "Longsword"},
        {"Berserker",      CharacterRace::HUMAN,    CharacterClass::BARBARIAN, 2.0f,   67, 16, 12, 9, "Greataxe"},
        {"Gladiator",      CharacterRace::HUMAN,    CharacterClass::FIGHTER,   5.0f,   112, 18, 15, 10, "Longsword"},
        {"Mage",           CharacterRace::HUMAN,    CharacterClass::WIZARD,    6.0f,   40, 9, 14, 17, "Fire wand"},
        {"Assassin",       CharacterRace::HUMAN,    CharacterClass::ROGUE,     8.0f,   78, 11, 16, 13, "Shortsword"},
        {"Archmage",       CharacterRace::HUMAN,    CharacterClass::WIZARD,    12.0f,  99, 10, 14, 20, "Fire wand"},
    };
    return enemies;
}

const std::vector<std::string>& DefaultNpcRoles()
{
    static const std::vector<std::string> roles = {
        "Innkeeper", "Blacksmith", "Merchant", "Healer", "Guard", "Noble", "Ruler", "Priest", "Farmer", "Scholar"};
    return roles;
}

} // namespace cforge
