#include "poi.h"
#include <algorithm>
#include <stdexcept>
#include "character/npc.h"

POI::POI(const std::string& name, Coordinate position, const Biome* biome)
    : biome{biome}
    , position{position}
{
    SetName(name);
}

void POI::SetName(const std::string& n)
{
    if (n.empty())
        throw std::invalid_argument("A POI needs a name");

    name = n;
}

void POI::MoveTo(Coordinate p, const Biome* b)
{
    position = p;
    biome = b;
}

std::vector<Character*> POI::GetCharacters() const
{
    return std::vector<Character*>(residents.begin(), residents.end());
}

const std::string& POI::GetName() const
{
    return name;
}

Coordinate POI::GetCoordinates() const
{
    return position;
}

const Biome* POI::GetBiome() const
{
    return biome;
}

void POI::SetDrops(const DropTable& d)
{
    drops = d;
}

const DropTable& POI::GetDrops() const
{
    return drops;
}

void POI::AddResident(NPC& npc)
{
    if (std::find(residents.begin(), residents.end(), &npc) == residents.end())
        residents.push_back(&npc);
}

void POI::RemoveResident(const NPC& npc)
{
    residents.erase(std::remove(residents.begin(), residents.end(), &npc), residents.end());
}

const std::vector<NPC*>& POI::GetResidents() const
{
    return residents;
}

bool POI::RefersTo(const Character& character) const
{
    return std::find(residents.begin(), residents.end(), &character) != residents.end();
}
