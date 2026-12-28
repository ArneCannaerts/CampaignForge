#include "forest.h"
#include <stdexcept>

namespace cforge
{

Forest::Forest(const std::string& name, Area area, float density)
    : Biome{name, area}
{
    SetDensity(density);   // validates the value
}

float Forest::GetDensity() const
{
    return density;
}

void Forest::SetDensity(float d)
{
    if (d < 0.0f || d > 1.0f)
        throw std::invalid_argument("Density must be between 0 and 1");

    density = d;
}

float Forest::TravelCostMultiplier() const
{
    return 1.0f + density;          // 1.0 (sparse) to 2.0 (dense)
}

float Forest::EncounterChance() const
{
    return 0.1f + 0.2f * density;   // 10% to 30%
}

BiomeKind Forest::GetKind() const
{
    return BiomeKind::FOREST;
}

} // namespace cforge
