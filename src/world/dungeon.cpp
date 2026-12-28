#include "dungeon.h"
#include <stdexcept>

namespace cforge
{

Dungeon::Dungeon(const std::string& name, Coordinate position, const Biome* biome, int difficulty)
    : POI{name, position, biome}
{
    SetDifficulty(difficulty);   // validates the value
}

int Dungeon::GetDifficulty() const
{
    return difficulty;
}

void Dungeon::SetDifficulty(int d)
{
    if (d < 1)
        throw std::invalid_argument("Difficulty must be at least 1");

    difficulty = d;
}

std::string Dungeon::Describe() const
{
    return "The dungeon " + GetName() + " (difficulty " + std::to_string(difficulty) + "), "
         + std::to_string(CountEnemies()) + " enemies lurk inside.";
}

bool Dungeon::IsSafeToRest() const
{
    return CountEnemies() == 0;   // defeated enemies are no danger any more
}

POIKind Dungeon::GetKind() const
{
    return POIKind::DUNGEON;
}

} // namespace cforge
