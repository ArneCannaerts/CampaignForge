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

void Dungeon::RemoveEnemy(const Enemy& enemy)
{
    enemies.erase(std::remove(enemies.begin(), enemies.end(), &enemy), enemies.end());
}

const std::vector<Enemy*>& Dungeon::GetEnemies() const
{
    return enemies;
}

std::vector<Character*> Dungeon::GetCharacters() const
{
    std::vector<Character*> all = POI::GetCharacters();
    all.insert(all.end(), enemies.begin(), enemies.end());
    return all;
}

int Dungeon::CountLivingEnemies() const
{
    return static_cast<int>(std::count_if(enemies.begin(), enemies.end(),
                                          [](const Enemy* enemy) { return enemy->IsAlive(); }));
}

std::string Dungeon::Describe() const
{
    return "The dungeon " + GetName() + " (difficulty " + std::to_string(difficulty) + "), "
         + std::to_string(CountLivingEnemies()) + " enemies lurk inside.";
}

bool Dungeon::IsSafeToRest() const
{
    return CountLivingEnemies() == 0;   // defeated enemies are no danger any more
}

POIKind Dungeon::GetKind() const
{
    return POIKind::DUNGEON;
}

bool Dungeon::RefersTo(const Character& character) const
{
    return std::find(enemies.begin(), enemies.end(), &character) != enemies.end()
           || POI::RefersTo(character);
}
