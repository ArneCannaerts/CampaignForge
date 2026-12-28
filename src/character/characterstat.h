#ifndef CHARACTERSTAT_H
#define CHARACTERSTAT_H

#include <array>
#include <cstddef>
#include <string>

namespace cforge
{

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

inline std::string ToString(StatType value)
{
    switch (value)
    {
    case StatType::STRENGTH: return "Strength";
    case StatType::DEXTERITY: return "Dexterity";
    case StatType::CONSTITUTION: return "Constitution";
    case StatType::INTELLIGENCE: return "Intelligence";
    case StatType::WISDOM: return "Wisdom";
    case StatType::CHARISMA: return "Charisma";
    case StatType::COUNT: return "Unknown";
    }
    return "Unknown";
}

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

} // namespace cforge

#endif // CHARACTERSTAT_H
