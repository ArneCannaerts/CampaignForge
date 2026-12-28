#ifndef DAMAGE_H
#define DAMAGE_H

#include "damage_enums.h"

namespace cforge
{

// One hit: how much damage and of which type. Brace-init in this order: DamageInstance{type, amount}.
struct DamageInstance
{
    DamageTypes type = DamageTypes::BLUDGEONING;
    int amount = 0;
};

} // namespace cforge

#endif // DAMAGE_H
