#ifndef CITY_H
#define CITY_H

#include "poi.h"
#include <vector>

class NPC;

// Vereiste 4: useful and correct inheritance (explain why)
// City erft van POI (naam, positie, biome) en voegt enkel stadspecifieke data toe: population en
// residents. Daarnaast implementeert City de abstracte functies van POI.
class City : public POI
{
public:
    City(const std::string& name, Coordinate position, const Biome* biome, int population = 0);

    int GetPopulation() const;
    void SetPopulation(int population);   // not negative

    // Residents are owned elsewhere; the city only refers to them.
    void AddResident(NPC& npc);
    const std::vector<NPC*>& GetResidents() const;

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;
    bool RefersTo(const Character& character) const override;

private:
    int population = 0;
    std::vector<NPC*> residents;
};

#endif // CITY_H
