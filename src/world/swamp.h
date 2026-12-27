#ifndef SWAMP_H
#define SWAMP_H

#include "biome.h"

class Swamp : public Biome
{
public:
    Swamp(const std::string& name, Area area, float waterLevel = 0.5f);

    float GetWaterLevel() const;
    void SetWaterLevel(float waterLevel);   // 0 (damp) .. 1 (flooded)

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    float waterLevel = 0.5f;
};

#endif // SWAMP_H
