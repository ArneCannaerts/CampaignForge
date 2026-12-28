#ifndef VOLCANIC_H
#define VOLCANIC_H

#include "biome.h"

namespace cforge
{

class Volcanic : public Biome
{
public:
    Volcanic(const std::string& name, Area area, float activity = 0.3f);

    float GetActivity() const;
    void SetActivity(float activity);   // 0 (dormant) .. 1 (erupting)

    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    float activity = 0.3f;
};

} // namespace cforge

#endif // VOLCANIC_H
