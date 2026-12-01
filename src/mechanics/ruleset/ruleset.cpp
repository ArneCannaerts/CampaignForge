#include "ruleset.h"

#include "character/character.h"     // full Character definition: we call c.GetStat()
#include "mechanics/dice/dice.h"     // Dice::RollDice, DiceTypes

// ---------------------------------------------------------------------
// Default implementations
// Rulesets inherit these unless they override them.
// ---------------------------------------------------------------------
int Ruleset::RollInitiative(const Character& c) const
{
    // d20 + DEX modifier. StatModifier() is virtual, so each ruleset's own
    // modifier formula is used here automatically.
    const int dexMod = StatModifier(c.GetStat(CharacterStats::DEXTERITY));
    return Dice::RollDice(DiceTypes::D20) + dexMod;
}