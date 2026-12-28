#ifndef ROUTE_H
#define ROUTE_H

#include <string>
#include <vector>

#include "world/area.h"

namespace cforge
{

class Map;

// What the players walk on. A main road is always safe and fast, but costs toll. A dirt path is free, but
// slower and less safe. The wilderness is slow and dangerous, but goes everywhere and hides things.
enum class Way
{
    MAIN_ROAD,
    DIRT_PATH,
    WILDERNESS
};

inline std::string ToString(Way value)
{
    switch (value)
    {
    case Way::MAIN_ROAD: return "Main road";
    case Way::DIRT_PATH: return "Dirt path";
    case Way::WILDERNESS: return "Wilderness";
    }
    return "Unknown";
}

// A line that the creator drew on the map of the world
struct Road
{
    Way way = Way::MAIN_ROAD;   // never the wilderness
    std::vector<Coordinate> points;
};

// A way to walk from one spot to another
struct Route
{
    struct Step
    {
        Coordinate to;
        Way way;
    };

    Way best = Way::WILDERNESS;   // the best kind of road in it
    std::vector<Step> steps;      // small ones
    double hours = 0;
    double danger = 0;            // how many times you can expect to meet something
    int toll = 0;                 // in gold, for one person
};

// At most one for each kind of way, the main road first. The last one goes straight through the wilderness.
std::vector<Route> FindRoutes(const Map& map, Coordinate from, Coordinate to);

double Distance(Coordinate a, Coordinate b);

} // namespace cforge

#endif // ROUTE_H
