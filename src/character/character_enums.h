#ifndef CHARACTER_ENUMS_H
#define CHARACTER_ENUMS_H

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

#endif // CHARACTER_ENUMS_H
