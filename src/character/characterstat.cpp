#include "characterstat.h"
#include <cmath>


CharacterStat::CharacterStat()
{
    stats.fill(DEFAULT_STAT);
}

int CharacterStat::GetStat(CharacterStats stat) const
{
    return stats.at(static_cast<std::size_t>(stat));
}

void CharacterStat::SetStat(CharacterStats stat, int value)
{
    stats.at(static_cast<std::size_t>(stat)) = value;
}

int CharacterStat::CalculateStatModifier(CharacterStats stat) const
{
    return static_cast<int>(std::floor((stats.at(static_cast<std::size_t>(stat)) - 10) / 2.0));
}
