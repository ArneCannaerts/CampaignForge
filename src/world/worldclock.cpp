#include "world/worldclock.h"

#include "world/biome.h"

namespace cforge
{

static constexpr int MORNING_HOUR = 7;

int DayOf(int hours)
{
    return hours / 24 + 1;
}

PartOfDay PartOfDayAt(int hours)
{
    const int hour = hours % 24;
    if (hour < 6 || hour >= 22)
        return PartOfDay::NIGHT;
    return hour < 12 ? PartOfDay::MORNING : hour < 18 ? PartOfDay::AFTERNOON : PartOfDay::EVENING;
}

int HoursUntilMorning(int hours)
{
    return (24 + MORNING_HOUR - hours % 24 - 1) % 24 + 1;   // at least 1
}

Weather WeatherAt(int hours, const Biome* biome)
{
    // A number that looks random, but is always the same for this part of the day
    const unsigned int part = static_cast<unsigned int>(hours / 6);
    const unsigned int number = (part * 2654435761u >> 16) % 10;

    const BiomeKind kind = biome != nullptr ? biome->GetKind() : BiomeKind::PLAINS;
    switch (kind)
    {
    case BiomeKind::DESERT:
    case BiomeKind::VOLCANIC:
        return PartOfDayAt(hours) == PartOfDay::NIGHT || number < 3 ? Weather::CLEAR : Weather::HOT;
    case BiomeKind::SNOW:
        return number < 3 ? Weather::CLEAR : number < 5 ? Weather::CLOUDY : Weather::SNOW;
    case BiomeKind::SWAMP:
        return number < 2 ? Weather::CLOUDY : number < 6 ? Weather::FOG : Weather::RAIN;
    default:
        return number < 4 ? Weather::CLEAR : number < 6 ? Weather::CLOUDY : number < 9 ? Weather::RAIN : Weather::FOG;
    }
}

} // namespace cforge
