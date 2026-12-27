#include "biome.h"
#include <stdexcept>

Biome::Biome(const std::string& name, Area area)
    : area{area}
{
    SetName(name);
}

void Biome::SetName(const std::string& n)
{
    if (n.empty())
        throw std::invalid_argument("A biome needs a name");

    name = n;
}

const std::string& Biome::GetName() const
{
    return name;
}

const Area& Biome::GetArea() const
{
    return area;
}