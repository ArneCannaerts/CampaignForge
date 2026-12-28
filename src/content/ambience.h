#ifndef AMBIENCE_H
#define AMBIENCE_H

#include <string>
#include <vector>

#include "world/worldclock.h"

namespace cforge
{

class Biome;
class POI;

// Small pieces of text that make the world feel alive. 'number' picks one of the options, the same
// number always gives the same text.

// What a place looks like when you get there: the description of the creator, or one that fits the kind of
// place. In the wild 'place' is nullptr, and then it describes the land.
std::string LookOf(const POI* place, const Biome* biome);

// What you see, hear and smell now. 'place' is nullptr in the wild.
std::string AmbientText(const POI* place, const Biome* biome, int hours, int number);

// What people in the street call out
std::vector<std::string> StreetTalk(PartOfDay time, Weather weather);

bool IsUnderRoof(const POI* place);   // no weather there

} // namespace cforge

#endif // AMBIENCE_H
