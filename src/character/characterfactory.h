#ifndef CHARACTERFACTORY_H
#define CHARACTERFACTORY_H

#include <memory>
#include "character/character_enums.h"
#include "character/playercharacter.h"
#include "character/npc.h"
#include "character/enemy.h"

namespace cforge
{

class Ruleset;

// Creates characters with valid starting health, so every new character is alive.
// The factory has no state and is not a Character: it only builds them.
// The ruleset is passed per call (not stored) because a Campaign can swap its ruleset.
class CharacterFactory
{
public:
    // Race and class must be set (not UNSET) because the starting health depends on them
    static std::unique_ptr<PlayerCharacter> CreatePlayerCharacter(CharacterRace race, CharacterClass characterClass, const Ruleset& rules);
    static std::unique_ptr<NPC> CreateNPC(CharacterRace race, CharacterClass characterClass, const Ruleset& rules);
    static std::unique_ptr<Enemy> CreateEnemy(CharacterRace race, CharacterClass characterClass, const Ruleset& rules);
};

} // namespace cforge

#endif // CHARACTERFACTORY_H
