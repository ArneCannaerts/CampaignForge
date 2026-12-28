#ifndef MAPSHAPES_H
#define MAPSHAPES_H

#include <vector>

#include "world/area.h"

namespace cforge
{

class Map;

// The calculations behind the drawing tools of the map. An outline is a line of points around an area.

// If a drawn line starts and ends at the edge of the map, the edge closes it: the smallest of the two
// sides gets filled. Any other line stays as it is, so its start and end get connected.
std::vector<Coordinate> CloseAlongEdge(std::vector<Coordinate> line);

// The outline of the empty space around a spot, up to the biomes and the edge of the map.
// Empty if there is already a biome on that spot.
std::vector<Coordinate> FindEmptySpace(const Map& map, Coordinate spot);

// Divides the whole map in random areas that touch each other
std::vector<std::vector<Coordinate>> MakeRandomOutlines(int count);

} // namespace cforge

#endif // MAPSHAPES_H
