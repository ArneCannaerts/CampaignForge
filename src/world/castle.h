#ifndef CASTLE_H
#define CASTLE_H

#include "poi.h"

namespace cforge
{

class NPC;

class Castle : public POI
{
public:
    Castle(const std::string& name, Coordinate position, const Biome* biome, int guardCount = 0);

    int GetGuardCount() const;
    void SetGuardCount(int guardCount);   // not negative

    // The ruler is owned elsewhere; the castle only refers to them.
    void SetRuler(NPC* npc);   // nullptr = no ruler
    const NPC* GetRuler() const;

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;
    bool RefersTo(const Character& character) const override;

private:
    int guardCount = 0;
    NPC* ruler = nullptr;
};

} // namespace cforge

#endif // CASTLE_H
