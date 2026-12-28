#include "plains.h"
#include <stdexcept>

namespace cforge
{

Plains::Plains(const std::string& name, Area area, float roadCoverage)
    : Biome{name, area}
{
    SetRoadCoverage(roadCoverage);   // validates the value
}

float Plains::GetRoadCoverage() const
{
    return roadCoverage;
}

void Plains::SetRoadCoverage(float r)
{
    if (r < 0.0f || r > 1.0f)
        throw std::invalid_argument("Road coverage must be between 0 and 1");

    roadCoverage = r;
}

float Plains::TravelCostMultiplier() const
{
    return 1.0f - 0.3f * roadCoverage;
}

float Plains::EncounterChance() const
{
    return 0.08f;
}

BiomeKind Plains::GetKind() const
{
    return BiomeKind::PLAINS;
}

} // namespace cforge
