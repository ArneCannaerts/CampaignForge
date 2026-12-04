#include "biome.h"
#include <stdexcept>

Biome::Biome(const std::string& name, Area area)
    : name{name}
    , area{area}
{
    if (name.empty())
        throw std::invalid_argument("A biome needs a name");
}

const std::string& Biome::GetName() const
{
    return name;
}

const Area& Biome::GetArea() const
{
    return area;
}