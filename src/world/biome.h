#ifndef BIOME_H
#define BIOME_H

#include "area.h"
#include <string>

class Biome
{
public:

    virtual ~Biome() = default;

protected:

    Biome(const std::string& name, Coordinate topLeft, Coordinate bottomRight);

    virtual float TravelCostMultiplier() const;
    virtual float EncounterChance() const;

private:
    Area area;
    std::string name;

};

#endif // BIOME_H
