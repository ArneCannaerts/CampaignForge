#ifndef RULESET_H
#define RULESET_H

#include <vector>

#include "combat/ability.h"
#include <string>

#include "character/characterstat.h"

namespace cforge
{

class Character;   // forward declarations: we only use references
class Weapon;

// Vereiste 2: useful and correct abstraction (explain why)
// Ruleset verbergt HOE een regel berekend wordt (modifier, XP-tabel, armor class) en toont enkel
// WAT je kan vragen. Character en Campaign werken met deze interface en hoeven niets te weten
// over D&D-formules.
// Vereiste 8: useful and correct abstract base class
// Ruleset heeft pure virtuele functies (= 0) en kan dus nooit zelf aangemaakt worden. Het is
// enkel een contract waaraan elke concrete ruleset (DnD5eRuleset, later CustomRuleset) moet
// voldoen.
// Abstract interface: "the rules of the game".
// Concrete rulesets (DnD5eRuleset, CustomRuleset) implement it.
class Ruleset
{
public:
    // Vereiste 10: no mistake in object-oriented programming
    // Virtuele destructor: Campaign verwijdert de ruleset via een Ruleset-pointer (unique_ptr).
    // Zonder virtual zou enkel de basis opgeruimd worden en niet de afgeleide klasse.
    virtual ~Ruleset() = default;

    virtual std::string GetName() const = 0;

    // Stats
    virtual int  StatModifier(int score) const = 0;
    virtual bool IsValidStat(int score) const = 0;
    // What a class can do in a fight at this level
    virtual std::vector<Ability> Abilities(CharacterClass characterClass, int level) const;
    virtual int StatCap() const { return 20; }   // how high a player can raise a stat

    // Levelling
    virtual int MaxLevel() const = 0;
    virtual int XpForLevel(int level) const = 0;
    virtual int ProficiencyBonus(int level) const = 0;

    // Challenge: XP an enemy with this challenge rating is worth
    virtual int XpForChallenge(float cr) const = 0;

    // Health
    virtual int MaxHealth(const Character& c) const = 0;
    virtual int LevelUpHealth(const Character& c) const = 0;

    //Armor
    virtual int ArmorClass(const Character& c) const = 0;

    // Combat
    virtual int AttackBonus(const Character& attacker, const Weapon& weapon) const = 0;
    virtual bool SavingThrow(const Character& c, StatType stat, int dc) const = 0;

    // Vereiste 9: useful and correct virtual function
    // Ook deze twee hebben een standaardimplementatie (de 5e regels: 20 is altijd raak en een
    // critical, 1 is altijd mis) die een ruleset kan overschrijven.
    // 'naturalRoll' is de kale d20-worp, zonder bonus.
    virtual bool IsCriticalHit(int naturalRoll) const;
    virtual bool AttackHits(int naturalRoll, int attackBonus, int targetArmorClass) const;

    //Rolling
    // Vereiste 9: useful and correct virtual function
    // Deze virtuele functie is niet puur: ze heeft een standaardimplementatie (d20 + DEX-
    // modifier) die een ruleset mag overschrijven als de regels anders zijn.
    virtual int RollInitiative(const Character& c) const;
};

} // namespace cforge

#endif // RULESET_H
