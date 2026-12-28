#ifndef ATTACKRESULT_H
#define ATTACKRESULT_H

#include <string>

#include "mechanics/check.h"

namespace cforge
{

class Character;

// What happened during one attack. A plain value type: Encounter::Attack() fills it in and the UI
// can show it. damageDealt is the health the target really lost, so armor resistance and enemy
// immunity are already included (an immune enemy takes 0).
struct AttackResult
{
    bool hit = false;
    bool critical = false;
    int damageDealt = 0;
    std::string description;   // ready to show, e.g. "Aria hits Goblin for 7 damage"
};

// One thing that happened in a fight, so the screen can show them one after the other
struct FightEvent
{
    const Character* actor = nullptr;
    const Character* target = nullptr;   // nullptr if it isn't about somebody else
    Check check;                         // the d20 that was rolled, roll = 0 if there was none
    bool critical = false;
    int damage = 0;
    int healing = 0;
    int healthAfter = 0;                 // of the target
    std::string text;                    // ready to show
};

} // namespace cforge

#endif // ATTACKRESULT_H
