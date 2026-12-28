#include "caves.h"
#include <algorithm>
#include <stdexcept>

namespace cforge
{

Caves::Caves(const std::string& name, Area area, int depth)
    : Biome{name, area}
{
    SetDepth(depth);   // validates the value
}

int Caves::GetDepth() const
{
    return depth;
}

void Caves::SetDepth(int d)
{
    if (d < 0)
        throw std::invalid_argument("Depth can't be negative");

    depth = d;
}

float Caves::TravelCostMultiplier() const
{
    return 1.5f + std::min(depth, 500) / 500.0f;
}

float Caves::EncounterChance() const
{
    return 0.25f + 0.15f * std::min(depth, 500) / 500.0f;
}

BiomeKind Caves::GetKind() const
{
    return BiomeKind::CAVES;
}

} // namespace cforge
