#ifndef CHARACTER_ENUMS_H
#define CHARACTER_ENUMS_H

#include <string>

namespace cforge
{

// The 9 races from the D&D 5e Player's Handbook
enum class CharacterRace{
    DRAGONBORN,
    DWARF,
    ELF,
    GNOME,
    HALF_ELF,
    HALFLING,
    HALF_ORC,
    HUMAN,
    TIEFLING,
    UNSET
};

// The 12 classes from the D&D 5e Player's Handbook
enum class CharacterClass{
    BARBARIAN,
    BARD,
    CLERIC,
    DRUID,
    FIGHTER,
    MONK,
    PALADIN,
    RANGER,
    ROGUE,
    SORCERER,
    WARLOCK,
    WIZARD,
    UNSET
};

enum class CharacterAttitude{
    FRIENDLY,
    NEUTRAL,
    HOSTILE,
    UNSET
};

inline std::string ToString(CharacterRace value)
{
    switch (value)
    {
    case CharacterRace::DRAGONBORN: return "Dragonborn";
    case CharacterRace::DWARF: return "Dwarf";
    case CharacterRace::ELF: return "Elf";
    case CharacterRace::GNOME: return "Gnome";
    case CharacterRace::HALF_ELF: return "Half-elf";
    case CharacterRace::HALFLING: return "Halfling";
    case CharacterRace::HALF_ORC: return "Half-orc";
    case CharacterRace::HUMAN: return "Human";
    case CharacterRace::TIEFLING: return "Tiefling";
    case CharacterRace::UNSET: return "Unset";
    }
    return "Unknown";
}

inline std::string ToString(CharacterClass value)
{
    switch (value)
    {
    case CharacterClass::BARBARIAN: return "Barbarian";
    case CharacterClass::BARD: return "Bard";
    case CharacterClass::CLERIC: return "Cleric";
    case CharacterClass::DRUID: return "Druid";
    case CharacterClass::FIGHTER: return "Fighter";
    case CharacterClass::MONK: return "Monk";
    case CharacterClass::PALADIN: return "Paladin";
    case CharacterClass::RANGER: return "Ranger";
    case CharacterClass::ROGUE: return "Rogue";
    case CharacterClass::SORCERER: return "Sorcerer";
    case CharacterClass::WARLOCK: return "Warlock";
    case CharacterClass::WIZARD: return "Wizard";
    case CharacterClass::UNSET: return "Unset";
    }
    return "Unknown";
}

inline std::string ToString(CharacterAttitude value)
{
    switch (value)
    {
    case CharacterAttitude::FRIENDLY: return "Friendly";
    case CharacterAttitude::NEUTRAL: return "Neutral";
    case CharacterAttitude::HOSTILE: return "Hostile";
    case CharacterAttitude::UNSET: return "Unset";
    }
    return "Unknown";
}

} // namespace cforge

#endif // CHARACTER_ENUMS_H
