#include "city.h"
#include <stdexcept>

namespace cforge
{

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

std::string City::Describe() const
{
    return "The city of " + GetName() + ", home to " + std::to_string(population) + " people.";
}

bool City::IsSafeToRest() const
{
    return CountEnemies() == 0;
}

POIKind City::GetKind() const
{
    return POIKind::CITY;
}

} // namespace cforge
