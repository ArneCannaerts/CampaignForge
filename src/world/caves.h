#ifndef CAVES_H
#define CAVES_H

#include "biome.h"

class Caves : public Biome
{
public:
    Caves(const std::string& name, Area area, int depth = 50);

    int GetDepth() const;
    void SetDepth(int depth);   // metres below the surface, not negative

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    int depth = 50;
};

#endif // CAVES_H
