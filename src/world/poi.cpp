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

void POI::AddDrop(ItemID item, int chance)
{
    drops.Add(item, chance);
}

const DropTable& POI::GetDrops() const
{
    return drops;
}

bool POI::RefersTo(const Character& /*character*/) const
{
    return false;   // a place without characters refers to nobody
}
