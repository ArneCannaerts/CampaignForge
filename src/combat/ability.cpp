#include "combat/ability.h"

#include <algorithm>

namespace cforge
{

// In the order of the fields of Ability: name, description, level, uses, bonus action, kind, target,
// dice, damage type, stat, stat of the saving throw, condition and number of hits
static std::vector<Ability> AllAbilities(CharacterClass characterClass)
{
    switch (characterClass)
    {
    case CharacterClass::BARBARIAN:
        return {
        {"Rage", "Hit harder and take half damage from weapons for the whole fight.",
         1, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::RAGING, 1},
        {"Reckless Attack", "Attack with advantage, but everybody has advantage against you until your next turn.",
         1, 0, 0, AbilityKind::WEAPON, AbilityTarget::ENEMY, {1, DiceTypes::D4}, DamageTypes::SLASHING, StatType::STRENGTH, StatType::DEXTERITY, Condition::RECKLESS, 1}};
    case CharacterClass::BARD:
        return {
        {"Vicious Mockery", "An insult that hurts: 1d4 damage, and the next attack of the target has disadvantage.",
         1, 0, 0, AbilityKind::SAVE, AbilityTarget::ENEMY, {1, DiceTypes::D4}, DamageTypes::PSYCHIC, StatType::CHARISMA, StatType::WISDOM, Condition::DISTRACTED, 1},
        {"Bardic Inspiration", "A friend adds 1d6 to the next attack roll.",
         1, 3, 1, AbilityKind::CONDITION, AbilityTarget::ALLY, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::CHARISMA, StatType::DEXTERITY, Condition::INSPIRED, 1},
        {"Healing Word", "Heals somebody for 1d4 + your modifier. Also gets a fallen friend back up.",
         2, 2, 1, AbilityKind::HEAL, AbilityTarget::ALLY, {1, DiceTypes::D4}, DamageTypes::RADIANT, StatType::CHARISMA, StatType::DEXTERITY, Condition::NONE, 1}};
    case CharacterClass::CLERIC:
        return {
        {"Sacred Flame", "Holy fire from above: 1d8 damage, half if the target jumps aside.",
         1, 0, 0, AbilityKind::SAVE, AbilityTarget::ENEMY, {1, DiceTypes::D8}, DamageTypes::RADIANT, StatType::WISDOM, StatType::DEXTERITY, Condition::NONE, 1},
        {"Healing Word", "Heals somebody for 1d4 + your modifier. Also gets a fallen friend back up.",
         1, 2, 1, AbilityKind::HEAL, AbilityTarget::ALLY, {1, DiceTypes::D4}, DamageTypes::RADIANT, StatType::WISDOM, StatType::DEXTERITY, Condition::NONE, 1},
        {"Bless", "Everybody on your side adds 1d4 to attack rolls for the whole fight.",
         2, 1, 0, AbilityKind::CONDITION, AbilityTarget::ALLIES, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::WISDOM, StatType::DEXTERITY, Condition::BLESSED, 1}};
    case CharacterClass::DRUID:
        return {
        {"Produce Flame", "Throw a flame from your hand: 1d8 damage.",
         1, 0, 0, AbilityKind::SPELL_ATTACK, AbilityTarget::ENEMY, {1, DiceTypes::D8}, DamageTypes::FIRE, StatType::WISDOM, StatType::DEXTERITY, Condition::NONE, 1},
        {"Healing Word", "Heals somebody for 1d4 + your modifier. Also gets a fallen friend back up.",
         1, 2, 1, AbilityKind::HEAL, AbilityTarget::ALLY, {1, DiceTypes::D4}, DamageTypes::RADIANT, StatType::WISDOM, StatType::DEXTERITY, Condition::NONE, 1},
        {"Thunderwave", "A wave of thunder hits every opponent for 2d8, half if they resist.",
         2, 1, 0, AbilityKind::SAVE, AbilityTarget::ALL_ENEMIES, {2, DiceTypes::D8}, DamageTypes::THUNDER, StatType::WISDOM, StatType::CONSTITUTION, Condition::NONE, 1}};
    case CharacterClass::FIGHTER:
        return {
        {"Second Wind", "Take a deep breath and heal yourself for 1d10.",
         1, 1, 1, AbilityKind::HEAL, AbilityTarget::SELF, {1, DiceTypes::D10}, DamageTypes::FORCE, StatType::CONSTITUTION, StatType::DEXTERITY, Condition::NONE, 1},
        {"Heavy Strike", "An attack with your weapon that does 1d8 extra damage.",
         1, 2, 0, AbilityKind::WEAPON, AbilityTarget::ENEMY, {1, DiceTypes::D8}, DamageTypes::BLUDGEONING, StatType::STRENGTH, StatType::DEXTERITY, Condition::NONE, 1},
        {"Action Surge", "Do two things this turn instead of one.",
         2, 1, 1, AbilityKind::EXTRA_ACTION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::NONE, 1}};
    case CharacterClass::MONK:
        return {
        {"Flurry of Blows", "Two quick punches after your attack, 1d4 each.",
         1, 2, 1, AbilityKind::SPELL_ATTACK, AbilityTarget::ENEMY, {1, DiceTypes::D4, 2}, DamageTypes::BLUDGEONING, StatType::DEXTERITY, StatType::DEXTERITY, Condition::NONE, 2},
        {"Patient Defense", "Attacks against you have disadvantage until your next turn.",
         1, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::DODGING, 1},
        {"Stunning Strike", "A punch to a weak spot: 2d6 damage, and the next attack of the target has disadvantage.",
         2, 1, 0, AbilityKind::SAVE, AbilityTarget::ENEMY, {2, DiceTypes::D6}, DamageTypes::BLUDGEONING, StatType::DEXTERITY, StatType::CONSTITUTION, Condition::DISTRACTED, 1}};
    case CharacterClass::PALADIN:
        return {
        {"Lay on Hands", "Heals somebody for 1d4 + 4. Also gets a fallen friend back up.",
         1, 1, 0, AbilityKind::HEAL, AbilityTarget::ALLY, {1, DiceTypes::D4, 4}, DamageTypes::RADIANT, StatType::STRENGTH, StatType::DEXTERITY, Condition::NONE, 1},
        {"Divine Smite", "An attack with your weapon that does 2d8 extra holy damage.",
         1, 2, 0, AbilityKind::WEAPON, AbilityTarget::ENEMY, {2, DiceTypes::D8}, DamageTypes::RADIANT, StatType::STRENGTH, StatType::DEXTERITY, Condition::NONE, 1},
        {"Bless", "Everybody on your side adds 1d4 to attack rolls for the whole fight.",
         2, 1, 0, AbilityKind::CONDITION, AbilityTarget::ALLIES, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::CHARISMA, StatType::DEXTERITY, Condition::BLESSED, 1}};
    case CharacterClass::RANGER:
        return {
        {"Hunter's Mark", "You do 1d6 extra damage with every hit for the whole fight.",
         1, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::MARKING, 1},
        {"Cure Wounds", "Heals somebody for 1d8 + your modifier. Also gets a fallen friend back up.",
         1, 1, 0, AbilityKind::HEAL, AbilityTarget::ALLY, {1, DiceTypes::D8}, DamageTypes::RADIANT, StatType::WISDOM, StatType::DEXTERITY, Condition::NONE, 1},
        {"Volley", "Arrows rain on every opponent: 1d8 damage, half if they jump aside.",
         2, 1, 0, AbilityKind::SAVE, AbilityTarget::ALL_ENEMIES, {1, DiceTypes::D8}, DamageTypes::PIERCING, StatType::DEXTERITY, StatType::DEXTERITY, Condition::NONE, 1}};
    case CharacterClass::ROGUE:
        return {
        {"Sneak Attack", "An attack with 1d6 extra damage. Needs advantage, or a friend who keeps the target busy.",
         1, 0, 0, AbilityKind::WEAPON, AbilityTarget::ENEMY, {1, DiceTypes::D6}, DamageTypes::PIERCING, StatType::STRENGTH, StatType::DEXTERITY, Condition::NONE, 1},
        {"Hide", "Disappear in the shadows: your next attack has advantage.",
         1, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::ADVANTAGE, 1},
        {"Uncanny Dodge", "Attacks against you have disadvantage until your next turn.",
         2, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::DODGING, 1}};
    case CharacterClass::SORCERER:
        return {
        {"Fire Bolt", "A bolt of fire: 1d10 damage.",
         1, 0, 0, AbilityKind::SPELL_ATTACK, AbilityTarget::ENEMY, {1, DiceTypes::D10}, DamageTypes::FIRE, StatType::CHARISMA, StatType::DEXTERITY, Condition::NONE, 1},
        {"Burning Hands", "Flames hit every opponent for 2d6, half if they jump aside.",
         1, 2, 0, AbilityKind::SAVE, AbilityTarget::ALL_ENEMIES, {2, DiceTypes::D6}, DamageTypes::FIRE, StatType::CHARISMA, StatType::DEXTERITY, Condition::NONE, 1},
        {"Shield", "You get 5 extra armor class until your next turn.",
         2, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::SHIELDED, 1}};
    case CharacterClass::WARLOCK:
        return {
        {"Eldritch Blast", "A beam of dark energy: 1d10 damage.",
         1, 0, 0, AbilityKind::SPELL_ATTACK, AbilityTarget::ENEMY, {1, DiceTypes::D10}, DamageTypes::FORCE, StatType::CHARISMA, StatType::DEXTERITY, Condition::NONE, 1},
        {"Hex", "A curse: you do 1d6 extra damage with every hit for the whole fight.",
         1, 2, 1, AbilityKind::CONDITION, AbilityTarget::SELF, {1, DiceTypes::D4}, DamageTypes::FORCE, StatType::STRENGTH, StatType::DEXTERITY, Condition::MARKING, 1},
        {"Arms of Hadar", "Dark tentacles hit every opponent for 2d6, half if they resist.",
         2, 1, 0, AbilityKind::SAVE, AbilityTarget::ALL_ENEMIES, {2, DiceTypes::D6}, DamageTypes::NECROTIC, StatType::CHARISMA, StatType::STRENGTH, Condition::NONE, 1}};
    case CharacterClass::WIZARD:
        return {
        {"Fire Bolt", "A bolt of fire: 1d10 damage.",
         1, 0, 0, AbilityKind::SPELL_ATTACK, AbilityTarget::ENEMY, {1, DiceTypes::D10}, DamageTypes::FIRE, StatType::INTELLIGENCE, StatType::DEXTERITY, Condition::NONE, 1},
        {"Magic Missile", "Three darts of light that never miss: 3d4 + 3 damage.",
         1, 2, 0, AbilityKind::ALWAYS_HITS, AbilityTarget::ENEMY, {3, DiceTypes::D4, 3}, DamageTypes::FORCE, StatType::INTELLIGENCE, StatType::DEXTERITY, Condition::NONE, 1},
        {"Thunderwave", "A wave of thunder hits every opponent for 2d8, half if they resist.",
         2, 1, 0, AbilityKind::SAVE, AbilityTarget::ALL_ENEMIES, {2, DiceTypes::D8}, DamageTypes::THUNDER, StatType::INTELLIGENCE, StatType::CONSTITUTION, Condition::NONE, 1}};
    case CharacterClass::UNSET:
        break;
    }
    return {};
}

std::vector<Ability> ClassAbilities(CharacterClass characterClass, int level)
{
    std::vector<Ability> abilities = AllAbilities(characterClass);
    abilities.erase(std::remove_if(abilities.begin(), abilities.end(),
                                   [level](const Ability& a) { return a.level > level; }),
                    abilities.end());

    for (Ability& a : abilities)
        ScaleWithLevel(a, level);
    return abilities;
}

void ScaleWithLevel(Ability& ability, int level)
{
    // 5e: what you can do without a limit gets one die stronger at level 5, 11 and 17
    const int extraDice = level < 5 ? 0 : level < 11 ? 1 : level < 17 ? 2 : 3;
    if (ability.uses == 0)
        ability.dice = DiceRoll(ability.dice.GetCount() + extraDice, ability.dice.GetDie(), ability.dice.GetBonus());
}

int MaxUses(const Ability& ability, int level)
{
    return ability.uses == 0 ? 0 : ability.uses + level / 3;
}

} // namespace cforge
