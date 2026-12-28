#ifndef DUNGEON_H
#define DUNGEON_H

#include "poi.h"

namespace cforge
{

class Dungeon : public POI
{
public:
    Dungeon(const std::string& name, Coordinate position, const Biome* biome, int difficulty = 1);

    int GetDifficulty() const;
    void SetDifficulty(int difficulty);   // at least 1

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;

private:
    int difficulty = 1;
};

} // namespace cforge

#endif // DUNGEON_H
