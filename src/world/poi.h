#ifndef POI_H
#define POI_H

#include "area.h"

class Biome;

class POI
{
public:
    POI();
    virtual ~POI() = default;

private:
    Biome* biome = nullptr;
    Area area;
};

#endif // POI_H
