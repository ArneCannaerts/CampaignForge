#ifndef DESERT_H
#define DESERT_H

#include "biome.h"

namespace cforge
{

class Desert : public Biome
{
public:
    Desert(const std::string& name, Area area, int dayTemperature = 40);

    int GetDayTemperature() const;
    void SetDayTemperature(int dayTemperature);   // degrees Celsius at noon, 20 .. 70

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    int dayTemperature = 40;
};

} // namespace cforge

#endif // DESERT_H
