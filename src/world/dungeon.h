#ifndef DUNGEON_H
#define DUNGEON_H

#include "poi.h"
#include <vector>

class Enemy;

class Dungeon : public POI
{
public:
    Dungeon(const std::string& name, Coordinate position, const Biome* biome, int difficulty = 1);

    int GetDifficulty() const;
    void SetDifficulty(int difficulty);   // at least 1

    // Enemies are owned elsewhere; the dungeon only refers to them.
    void AddEnemy(Enemy& enemy);
    void RemoveEnemy(const Enemy& enemy);
    const std::vector<Enemy*>& GetEnemies() const;
    std::vector<Character*> GetCharacters() const override;

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;
    bool RefersTo(const Character& character) const override;

private:
    int CountLivingEnemies() const;

    int difficulty = 1;
    std::vector<Enemy*> enemies;
};

#endif // DUNGEON_H
