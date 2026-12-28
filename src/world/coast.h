#ifndef COAST_H
#define COAST_H

#include "biome.h"

namespace cforge
{

class Coast : public Biome
{
public:
    Coast(const std::string& name, Area area, int tideRange = 3);

    int GetTideRange() const;
    void SetTideRange(int tideRange);   // metres between low and high tide, not negative

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    int tideRange = 3;
};

} // namespace cforge

#endif // COAST_H
