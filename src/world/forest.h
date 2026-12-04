#ifndef FOREST_H
#define FOREST_H

#include "biome.h"

class Forest : public Biome
{
public:
    Forest(const std::string& name, Area area, float density = 0.5f);

    float GetDensity() const;
    void SetDensity(float density);

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;

private:
    float density = 0.5f;
};
#endif // FOREST_H
