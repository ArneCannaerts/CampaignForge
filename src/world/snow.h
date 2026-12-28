#ifndef SNOW_H
#define SNOW_H

#include "biome.h"

namespace cforge
{

class Snow : public Biome
{
public:
    Snow(const std::string& name, Area area, int snowDepth = 50);

    int GetSnowDepth() const;
    void SetSnowDepth(int snowDepth);   // centimetres, not negative

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    int snowDepth = 50;
};

} // namespace cforge

#endif // SNOW_H
