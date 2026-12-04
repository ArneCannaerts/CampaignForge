#include "poi.h"
#include <stdexcept>

POI::POI(const std::string& name, Coordinate position, const Biome* biome)
    : biome{biome}
    , position{position}
    , name{name}
{
    if (name.empty())
        throw std::invalid_argument("A POI needs a name");
}

const std::string& POI::GetName() const
{
    return name;
}

Coordinate POI::GetCoordinates() const
{
    return position;
}

const Biome* POI::GetBiome() const
{
    return biome;
}
