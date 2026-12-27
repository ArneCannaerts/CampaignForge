#ifndef MOUNTAINS_H
#define MOUNTAINS_H

#include "biome.h"

class Mountains : public Biome
{
public:
    Mountains(const std::string& name, Area area, int altitude = 1000);

    int GetAltitude() const;
    void SetAltitude(int altitude);   // metres above sea level, not negative

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    int altitude = 1000;
};

#endif // MOUNTAINS_H