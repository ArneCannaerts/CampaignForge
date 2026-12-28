#include "mountain.h"
#include <algorithm>
#include <stdexcept>

namespace cforge
{

namespace {
constexpr int MAX_ALTITUDE = 9000;   // the scale tops out here
}

Mountains::Mountains(const std::string& name, Area area, int altitude)
    : Biome{name, area}
{
    SetAltitude(altitude);
}

int Mountains::GetAltitude() const
{
    return altitude;
}

void Mountains::SetAltitude(int a)
{
    if (a < 0)
        throw std::invalid_argument("Altitude can't be negative");

    altitude = a;
}

float Mountains::TravelCostMultiplier() const
{
    const float height = std::min(altitude, MAX_ALTITUDE) / static_cast<float>(MAX_ALTITUDE);
    return 1.5f + 2.0f * height;     // 1.5 to 3.5
}

float Mountains::EncounterChance() const
{
    const float height = std::min(altitude, MAX_ALTITUDE) / static_cast<float>(MAX_ALTITUDE);
    return 0.15f + 0.15f * height;   // 15% to 30%
}

BiomeKind Mountains::GetKind() const
{
    return BiomeKind::MOUNTAINS;
}

} // namespace cforge
