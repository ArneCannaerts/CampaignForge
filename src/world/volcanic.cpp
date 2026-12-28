#include "volcanic.h"
#include <stdexcept>

namespace cforge
{

Volcanic::Volcanic(const std::string& name, Area area, float activity)
    : Biome{name, area}
{
    SetActivity(activity);   // validates the value
}

float Volcanic::GetActivity() const
{
    return activity;
}

void Volcanic::SetActivity(float a)
{
    if (a < 0.0f || a > 1.0f)
        throw std::invalid_argument("Activity must be between 0 and 1");

    activity = a;
}

float Volcanic::TravelCostMultiplier() const
{
    return 1.5f + activity;
}

float Volcanic::EncounterChance() const
{
    return 0.2f + 0.2f * activity;
}

BiomeKind Volcanic::GetKind() const
{
    return BiomeKind::VOLCANIC;
}

} // namespace cforge
