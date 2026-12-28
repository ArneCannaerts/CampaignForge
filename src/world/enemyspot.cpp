#include "world/enemyspot.h"

namespace cforge
{

EnemySpot::EnemySpot(const std::string& name, Coordinate position, const Biome* biome)
    : POI{name, position, biome}
{
}

bool EnemySpot::IsCleared() const
{
    return CountEnemies() == 0;
}

std::string EnemySpot::Describe() const
{
    const int count = CountEnemies();
    if (count == 0)
        return GetName() + ": nobody is left to fight here.";
    return GetName() + ": " + std::to_string(count) + (count == 1 ? " enemy." : " enemies.");
}

bool EnemySpot::IsSafeToRest() const
{
    return false;   // out in the open
}

POIKind EnemySpot::GetKind() const
{
    return POIKind::ENEMIES;
}

} // namespace cforge
