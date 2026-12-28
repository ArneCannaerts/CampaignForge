#ifndef SWAMP_H
#define SWAMP_H

#include "biome.h"

namespace cforge
{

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

} // namespace cforge

#endif // SWAMP_H
