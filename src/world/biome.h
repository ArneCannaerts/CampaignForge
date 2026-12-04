#ifndef BIOME_H
#define BIOME_H

#include "area.h"
#include <string>

class Biome
{
public:
    virtual ~Biome() = default;

    const std::string& GetName() const;
    const Area& GetArea() const;

    virtual float TravelCostMultiplier() const = 0;
    virtual float EncounterChance() const = 0;

protected:
    Biome(const std::string& name, Area area);

private:
    std::string name;
    Area area;
};

#endif // BIOME_H