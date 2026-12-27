#ifndef CHARACTERSTAT_H
#define CHARACTERSTAT_H

#include <array>
#include <cstddef>

enum class StatType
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

    int GetStat(StatType stat) const;
    void SetStat(StatType stat, int value);

private:
    std::array<int, static_cast<std::size_t>(StatType::COUNT)> stats{};

    static constexpr int DEFAULT_STAT = 10;
};

#endif // CHARACTERSTAT_H