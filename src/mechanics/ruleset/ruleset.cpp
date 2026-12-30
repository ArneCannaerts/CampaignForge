#include "ruleset.h"

#include "character/character.h"     // full Character definition: we call c.GetStat()
#include "mechanics/dice/dice.h"     // Dice::RollDice, DiceTypes

namespace cforge
{

// ---------------------------------------------------------------------
// Default implementations
// Rulesets inherit these unless they override them.
// ---------------------------------------------------------------------
std::vector<Ability> Ruleset::Abilities(CharacterClass characterClass, int level) const
{
    return ClassAbilities(characterClass, level);
}

int Ruleset::RollInitiative(const Character& c) const
{
    // d20 + DEX modifier. StatModifier() is virtual, so each ruleset's own
    // modifier formula is used here automatically.
    // Vereiste 9: useful and correct virtual function
    // StatModifier is virtueel, dus deze standaardimplementatie gebruikt automatisch de formule
    // van de actieve ruleset, ook al staat de code in de basisklasse.
    const int dexMod = StatModifier(c.GetStat(StatType::DEXTERITY));
    return Dice::RollDice(DiceTypes::D20) + dexMod;
}

bool Ruleset::IsCriticalHit(int naturalRoll) const
{
    return naturalRoll == 20;
}

bool Ruleset::AttackHits(int naturalRoll, int attackBonus, int targetArmorClass) const
{
    // A natural 20 always hits and a natural 1 always misses, whatever the armor class is
    if (IsCriticalHit(naturalRoll))
        return true;

    if (naturalRoll == 1)
        return false;

    return naturalRoll + attackBonus >= targetArmorClass;
}

} // namespace cforge
