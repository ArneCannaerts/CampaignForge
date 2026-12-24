#include "world/map.h"
#include <stdexcept>
#include "world/biome.h"
#include "world/poi.h"

Map::Map() {}

Map::~Map() = default;

Biome& Map::AddBiome(std::unique_ptr<Biome> b)
{
    if (!b)
    {
        throw std::invalid_argument("Biome cannot be null");
    }
    biomes.push_back(std::move(b));
    return *biomes.back();   // the vector holds pointers, so the address stays valid when it grows
}

POI& Map::AddPoi(std::unique_ptr<POI> p)
{
    if (!p)
    {
        throw std::invalid_argument("POI cannot be null");
    }
    pois.push_back(std::move(p));
    return *pois.back();
}

const std::vector<std::unique_ptr<Biome>>& Map::GetBiomes() const
{
    return biomes;
}

const std::vector<std::unique_ptr<POI>>& Map::GetPois() const
{
    return pois;
}
