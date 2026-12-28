#ifndef CITY_H
#define CITY_H

#include "poi.h"

namespace cforge
{

// Vereiste 4: useful and correct inheritance (explain why)
// City erft van POI (naam, positie, biome) en voegt enkel stadspecifieke data toe: population.
// Daarnaast implementeert City de abstracte functies van POI.
class City : public POI
{
public:
    City(const std::string& name, Coordinate position, const Biome* biome, int population = 0);

    int GetPopulation() const;
    void SetPopulation(int population);   // not negative

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;

private:
    int population = 0;
};

} // namespace cforge

#endif // CITY_H
