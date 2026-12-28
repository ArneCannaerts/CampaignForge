#ifndef PLAINS_H
#define PLAINS_H

#include "biome.h"

namespace cforge
{

class Plains : public Biome
{
public:
    Plains(const std::string& name, Area area, float roadCoverage = 0.3f);

    float GetRoadCoverage() const;
    void SetRoadCoverage(float roadCoverage);   // 0 (no roads) .. 1 (fully roaded)

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    float roadCoverage = 0.3f;
};

} // namespace cforge

#endif // PLAINS_H
