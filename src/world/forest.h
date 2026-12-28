#ifndef FOREST_H
#define FOREST_H

#include "biome.h"

namespace cforge
{

// Vereiste 4: useful and correct inheritance (explain why)
// Forest erft van Biome en krijgt zo naam en gebied gratis. Het voegt enkel eigen data toe
// (density) en vult de abstracte functies in.
class Forest : public Biome
{
public:
    Forest(const std::string& name, Area area, float density = 0.5f);

    float GetDensity() const;
    void SetDensity(float density);

    // Vereiste 9: useful and correct virtual function
    // Elke biome overschrijft deze virtuele functie met eigen regels. Forest laat de reiskost
    // stijgen met de density, Mountains met de hoogte. Code die via een Biome-pointer werkt,
    // krijgt automatisch de juiste waarde.
    float TravelCostMultiplier() const override;
    float EncounterChance() const override;
    BiomeKind GetKind() const override;

private:
    float density = 0.5f;
};

} // namespace cforge

#endif // FOREST_H
