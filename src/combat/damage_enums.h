#ifndef DAMAGE_ENUMS_H
#define DAMAGE_ENUMS_H

#include <string>

namespace cforge
{

enum class DamageTypes
{
    // Physical
    BLUDGEONING,
    PIERCING,
    SLASHING,

    // Elemental
    FIRE,
    COLD,
    LIGHTNING,
    THUNDER,

    // Magical / supernatural
    FORCE,
    NECROTIC,
    RADIANT,
    PSYCHIC,
    POISON,
    ACID,

    // Other
    EXPLOSIVE,
    TRUE_DAMAGE
};

inline std::string ToString(DamageTypes value)
{
    switch (value)
    {
    case DamageTypes::BLUDGEONING: return "Bludgeoning";
    case DamageTypes::PIERCING: return "Piercing";
    case DamageTypes::SLASHING: return "Slashing";
    case DamageTypes::FIRE: return "Fire";
    case DamageTypes::COLD: return "Cold";
    case DamageTypes::LIGHTNING: return "Lightning";
    case DamageTypes::THUNDER: return "Thunder";
    case DamageTypes::FORCE: return "Force";
    case DamageTypes::NECROTIC: return "Necrotic";
    case DamageTypes::RADIANT: return "Radiant";
    case DamageTypes::PSYCHIC: return "Psychic";
    case DamageTypes::POISON: return "Poison";
    case DamageTypes::ACID: return "Acid";
    case DamageTypes::EXPLOSIVE: return "Explosive";
    case DamageTypes::TRUE_DAMAGE: return "True damage";
    }
    return "Unknown";
}

} // namespace cforge

#endif // DAMAGE_ENUMS_H
