#include "dungeon.h"
#include <algorithm>
#include <stdexcept>
#include "character/enemy.h"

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

void Dungeon::AddEnemy(Enemy& enemy)
{
    if (std::find(enemies.begin(), enemies.end(), &enemy) == enemies.end())
        enemies.push_back(&enemy);
}

const std::vector<Enemy*>& Dungeon::GetEnemies() const
{
    return enemies;
}

std::string Dungeon::Describe() const
{
    return "The dungeon " + GetName() + " (difficulty " + std::to_string(difficulty) + "), "
         + std::to_string(enemies.size()) + " enemies lurk inside.";
}

bool Dungeon::IsSafeToRest() const
{
    return enemies.empty();
}

POIKind Dungeon::GetKind() const
{
    return POIKind::DUNGEON;
}

bool Dungeon::RefersTo(const Character& character) const
{
    return std::find(enemies.begin(), enemies.end(), &character) != enemies.end();
}
