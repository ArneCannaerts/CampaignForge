#include "desert.h"
#include <stdexcept>

namespace cforge
{

Desert::Desert(const std::string& name, Area area, int dayTemperature)
    : Biome{name, area}
{
    SetDayTemperature(dayTemperature);   // validates the value
}

int Desert::GetDayTemperature() const
{
    return dayTemperature;
}

void Desert::SetDayTemperature(int t)
{
    if (t < 20 || t > 70)
        throw std::invalid_argument("Temperature must be between 20 and 70");

    dayTemperature = t;
}

float Desert::TravelCostMultiplier() const
{
    return 1.3f + (dayTemperature - 20) / 100.0f;
}

float Desert::EncounterChance() const
{
    return 0.1f + (dayTemperature - 20) / 500.0f;
}

BiomeKind Desert::GetKind() const
{
    return BiomeKind::DESERT;
}

} // namespace cforge
