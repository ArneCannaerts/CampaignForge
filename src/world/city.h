#ifndef CITY_H
#define CITY_H

#include "poi.h"
#include <vector>

class NPC;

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

private:
    int population = 0;
    std::vector<NPC*> residents;
};

#endif // CITY_H
