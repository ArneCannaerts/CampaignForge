#include "castle.h"
#include <stdexcept>
#include "character/npc.h"

namespace cforge
{

Castle::Castle(const std::string& name, Coordinate position, const Biome* biome, int guardCount)
    : POI{name, position, biome}
{
    SetGuardCount(guardCount);   // validates the value
}

int Castle::GetGuardCount() const
{
    return guardCount;
}

void Castle::SetGuardCount(int g)
{
    if (g < 0)
        throw std::invalid_argument("Guard count can't be negative");

    guardCount = g;
}

void Castle::SetRuler(NPC* npc)
{
    ruler = npc;
}

const NPC* Castle::GetRuler() const
{
    return ruler;
}

std::string Castle::Describe() const
{
    return "The castle of " + GetName() + ", defended by " + std::to_string(guardCount) + " guards.";
}

bool Castle::IsSafeToRest() const
{
    return guardCount > 0 && CountEnemies() == 0;
}

POIKind Castle::GetKind() const
{
    return POIKind::CASTLE;
}

bool Castle::RefersTo(const Character& character) const
{
    return ruler == &character || POI::RefersTo(character);
}

} // namespace cforge
