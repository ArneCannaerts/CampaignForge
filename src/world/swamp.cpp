#include "swamp.h"
#include <stdexcept>

namespace cforge
{

Swamp::Swamp(const std::string& name, Area area, float waterLevel)
    : Biome{name, area}
{
    SetWaterLevel(waterLevel);   // validates the value
}

float Swamp::GetWaterLevel() const
{
    return waterLevel;
}

void Swamp::SetWaterLevel(float w)
{
    if (w < 0.0f || w > 1.0f)
        throw std::invalid_argument("Water level must be between 0 and 1");

    waterLevel = w;
}

float Swamp::TravelCostMultiplier() const
{
    return 1.5f + waterLevel;
}

float Swamp::EncounterChance() const
{
    return 0.2f + 0.1f * waterLevel;
}

BiomeKind Swamp::GetKind() const
{
    return BiomeKind::SWAMP;
}

} // namespace cforge
