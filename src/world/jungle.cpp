#include "jungle.h"
#include <stdexcept>

namespace cforge
{

Jungle::Jungle(const std::string& name, Area area, float humidity)
    : Biome{name, area}
{
    SetHumidity(humidity);   // validates the value
}

float Jungle::GetHumidity() const
{
    return humidity;
}

void Jungle::SetHumidity(float h)
{
    if (h < 0.0f || h > 1.0f)
        throw std::invalid_argument("Humidity must be between 0 and 1");

    humidity = h;
}

float Jungle::TravelCostMultiplier() const
{
    return 1.5f + 0.5f * humidity;
}

float Jungle::EncounterChance() const
{
    return 0.25f + 0.1f * humidity;
}

BiomeKind Jungle::GetKind() const
{
    return BiomeKind::JUNGLE;
}

} // namespace cforge
