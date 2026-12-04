#include "biome.h"

Biome::Biome(const std::string& name, Coordinate topLeft, Coordinate bottomRight)
    : name{name},
    area{topLeft, bottomRight}
{
}
