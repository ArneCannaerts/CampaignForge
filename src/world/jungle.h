#ifndef JUNGLE_H
#define JUNGLE_H

#include "biome.h"

namespace cforge
{

class Jungle : public Biome
{
public:
    Jungle(const std::string& name, Area area, float humidity = 0.8f);

    float GetHumidity() const;
    void SetHumidity(float humidity);   // 0 (dry) .. 1 (soaked)

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    float humidity = 0.8f;
};

} // namespace cforge

#endif // JUNGLE_H
