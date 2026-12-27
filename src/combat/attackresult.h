#ifndef ATTACKRESULT_H
#define ATTACKRESULT_H

#include <string>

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

#endif // ATTACKRESULT_H
