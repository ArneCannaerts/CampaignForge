#ifndef WORLDCLOCK_H
#define WORLDCLOCK_H

#include <string>

namespace cforge
{

class Biome;

// The time and the weather in the world of a campaign. The campaign only keeps the hours since
// midnight of the first day, everything else follows from that.

enum class PartOfDay
{
    MORNING,     // from 6
    AFTERNOON,   // from 12
    EVENING,     // from 18
    NIGHT        // from 22
};

inline std::string ToString(PartOfDay value)
{
    switch (value)
    {
    case PartOfDay::MORNING: return "Morning";
    case PartOfDay::AFTERNOON: return "Afternoon";
    case PartOfDay::EVENING: return "Evening";
    case PartOfDay::NIGHT: return "Night";
    }
    return "Unknown";
}

enum class Weather
{
    CLEAR,
    CLOUDY,
    RAIN,
    FOG,
    SNOW,
    HOT
};

inline std::string ToString(Weather value)
{
    switch (value)
    {
    case Weather::CLEAR: return "Clear sky";
    case Weather::CLOUDY: return "Clouds";
    case Weather::RAIN: return "Rain";
    case Weather::FOG: return "Fog";
    case Weather::SNOW: return "Snow";
    case Weather::HOT: return "Burning sun";
    }
    return "Unknown";
}

int DayOf(int hours);   // the first day is 1
PartOfDay PartOfDayAt(int hours);
int HoursUntilMorning(int hours);

// The same hour always gives the same weather, so it doesn't have to be saved. It changes a few times
// a day and fits the landscape (nullptr = open land).
Weather WeatherAt(int hours, const Biome* biome);

} // namespace cforge

#endif // WORLDCLOCK_H
