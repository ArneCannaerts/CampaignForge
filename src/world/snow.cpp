#include "snow.h"
#include <algorithm>
#include <stdexcept>

namespace cforge
{

Snow::Snow(const std::string& name, Area area, int snowDepth)
    : Biome{name, area}
{
    SetSnowDepth(snowDepth);   // validates the value
}

int Snow::GetSnowDepth() const
{
    return snowDepth;
}

void Snow::SetSnowDepth(int d)
{
    if (d < 0)
        throw std::invalid_argument("Snow depth can't be negative");

    snowDepth = d;
}

float Snow::TravelCostMultiplier() const
{
    return 1.3f + std::min(snowDepth, 200) / 200.0f;
}

float Snow::EncounterChance() const
{
    return 0.1f;
}

BiomeKind Snow::GetKind() const
{
    return BiomeKind::SNOW;
}

} // namespace cforge
