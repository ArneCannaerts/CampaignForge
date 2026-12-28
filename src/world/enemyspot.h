#ifndef ENEMYSPOT_H
#define ENEMYSPOT_H

#include "poi.h"

namespace cforge
{

// Vereiste 4: useful and correct inheritance (explain why)
// EnemySpot erft van POI: vijanden die ergens op de kaart staan zonder dat er een gebouw is. Zo
// werken vechten, buit en opslaan op dezelfde manier als bij een stad of kerker.
class EnemySpot : public POI
{
public:
    EnemySpot(const std::string& name, Coordinate position, const Biome* biome);

    bool IsCleared() const;   // true if there is nobody left to fight

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;
};

} // namespace cforge

#endif // ENEMYSPOT_H
