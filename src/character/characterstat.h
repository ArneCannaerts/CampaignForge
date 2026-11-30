#ifndef CHARACTERSTAT_H
#define CHARACTERSTAT_H

#include <array>
#include <cstddef>

enum class CharacterStats
{
    STRENGTH,
    DEXTERITY,
    CONSTITUTION,
    INTELLIGENCE,
    WISDOM,
    CHARISMA,
    COUNT
};

class CharacterStat
{
public:
    CharacterStat();

    int GetStat(CharacterStats stat) const;
    void SetStat(CharacterStats stat, int value);
    int CalculateStatModifier(CharacterStats stat) const;

private:
    std::array<int, static_cast<std::size_t>(CharacterStats::COUNT)> stats{};

    static constexpr int DEFAULT_STAT = 10;
};

#endif // CHARACTERSTAT_H