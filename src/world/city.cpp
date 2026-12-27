#include "city.h"
#include <algorithm>
#include <stdexcept>
#include "character/npc.h"

City::City(const std::string& name, Coordinate position, const Biome* biome, int population)
    : POI{name, position, biome}
{
    SetPopulation(population);   // validates the value
}

int City::GetPopulation() const
{
    return population;
}

void City::SetPopulation(int p)
{
    if (p < 0)
        throw std::invalid_argument("Population can't be negative");

    population = p;
}

void City::AddResident(NPC& npc)
{
    if (std::find(residents.begin(), residents.end(), &npc) == residents.end())
        residents.push_back(&npc);
}

const std::vector<NPC*>& City::GetResidents() const
{
    return residents;
}

std::string City::Describe() const
{
    return "The city of " + GetName() + ", home to " + std::to_string(population) + " people.";
}

bool City::IsSafeToRest() const
{
    return true;
}

POIKind City::GetKind() const
{
    return POIKind::CITY;
}

bool City::RefersTo(const Character& character) const
{
    return std::find(residents.begin(), residents.end(), &character) != residents.end();
}
