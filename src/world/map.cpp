#include "world/map.h"
#include <algorithm>
#include <stdexcept>
#include "world/biome.h"
#include "world/poi.h"

namespace cforge
{

// Vereiste 21: at least 2 default constructors
// Een nieuwe campaign begint met een lege kaart zonder biomes, plaatsen of wegen, die de maker
// daarna in de editor vult.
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

const Biome* Map::GetBiomeAt(Coordinate c) const
{
    const auto found = std::find_if(biomes.rbegin(), biomes.rend(),
                                    [c](const std::unique_ptr<Biome>& b) { return b->Contains(c); });
    return found == biomes.rend() ? nullptr : found->get();
}

void Map::RemoveBiome(const Biome& b)
{
    // A POI points at its biome, so that pointer would dangle
    for (const std::unique_ptr<POI>& p : pois)
    {
        if (p->GetBiome() == &b)
            throw std::logic_error(p->GetName() + " lies in this biome, remove it first");
    }
    biomes.erase(std::remove_if(biomes.begin(), biomes.end(),
                                [&b](const std::unique_ptr<Biome>& own) { return own.get() == &b; }),
                 biomes.end());
}

void Map::MoveToBack(const Biome& b)
{
    const auto found = std::find_if(biomes.begin(), biomes.end(),
                                    [&b](const std::unique_ptr<Biome>& own) { return own.get() == &b; });
    if (found != biomes.end())
        std::rotate(biomes.begin(), found, found + 1);   // to the front, the rest keeps its order
}

std::vector<POI*> Map::GetPlacesInside(const POI* outer) const
{
    std::vector<POI*> result;
    for (const std::unique_ptr<POI>& p : pois)
    {
        if (p->GetParent() == outer)
            result.push_back(p.get());
    }
    return result;
}

void Map::SetMapImage(const std::string& image)
{
    mapImage = image;
}

const std::string& Map::GetMapImage() const
{
    return mapImage;
}

void Map::RemovePoi(const POI& p)
{
    if (!GetPlacesInside(&p).empty())
        throw std::logic_error(GetPlacesInside(&p).front()->GetName() + " lies inside this place, remove it first");

    pois.erase(std::remove_if(pois.begin(), pois.end(),
                              [&p](const std::unique_ptr<POI>& own) { return own.get() == &p; }),
               pois.end());
}

void Map::AddRoad(const Road& road)
{
    if (road.points.size() < 2)
        throw std::invalid_argument("A road needs a begin and an end");
    roads.push_back(road);
}

void Map::RemoveRoad(int row)
{
    roads.erase(roads.begin() + row);
}

const std::vector<Road>& Map::GetRoads() const
{
    return roads;
}

} // namespace cforge
