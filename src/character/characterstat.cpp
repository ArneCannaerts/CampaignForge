#include "characterstat.h"

namespace cforge
{

CharacterStat::CharacterStat()
{
    stats.fill(DEFAULT_STAT);
}

int CharacterStat::GetStat(StatType stat) const
{
    return stats.at(static_cast<std::size_t>(stat));
}

void CharacterStat::SetStat(StatType stat, int value)
{
    stats.at(static_cast<std::size_t>(stat)) = value;
}

} // namespace cforge
