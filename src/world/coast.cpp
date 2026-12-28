#include "coast.h"
#include <algorithm>
#include <stdexcept>

namespace cforge
{

Coast::Coast(const std::string& name, Area area, int tideRange)
    : Biome{name, area}
{
    SetTideRange(tideRange);   // validates the value
}

int Coast::GetTideRange() const
{
    return tideRange;
}

void Coast::SetTideRange(int t)
{
    if (t < 0)
        throw std::invalid_argument("Tide range can't be negative");

    tideRange = t;
}

float Coast::TravelCostMultiplier() const
{
    return 1.0f + std::min(tideRange, 10) / 20.0f;
}

float Coast::EncounterChance() const
{
    return 0.1f;
}

BiomeKind Coast::GetKind() const
{
    return BiomeKind::COAST;
}

} // namespace cforge
