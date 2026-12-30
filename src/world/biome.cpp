#include "biome.h"
#include <algorithm>
#include <stdexcept>

namespace cforge
{

Biome::Biome(const std::string& name, Area area)
    : area{area}
{
    SetName(name);

    const Coordinate a = area.GetTopLeft();
    const Coordinate b = area.GetBottomRight();
    outline = {a, {b.x, a.y}, b, {a.x, b.y}};
}

void Biome::SetName(const std::string& n)
{
    if (n.empty())
        throw std::invalid_argument("A biome needs a name");

    name = n;
}

const std::string& Biome::GetName() const
{
    return name;
}

const Area& Biome::GetArea() const
{
    return area;
}

const std::vector<Coordinate>& Biome::GetOutline() const
{
    return outline;
}

void Biome::SetOutline(const std::vector<Coordinate>& points)
{
    if (points.empty())
        throw std::invalid_argument("A biome needs an outline");

    Coordinate topLeft = points.front();
    Coordinate bottomRight = points.front();
    for (const Coordinate p : points)
    {
        topLeft = {std::min(topLeft.x, p.x), std::max(topLeft.y, p.y)};
        bottomRight = {std::max(bottomRight.x, p.x), std::min(bottomRight.y, p.y)};
    }
    area = Area(topLeft, bottomRight);   // throws if it has no width or height
    outline = points;
}

bool Biome::Contains(Coordinate c) const
{
    // Walk to the right from c and count how often you cross the outline: odd means inside
    bool inside = false;
    for (std::size_t i = 0; i < outline.size(); i++)
    {
        const Coordinate a = outline[i];
        const Coordinate b = outline[(i + 1) % outline.size()];   // the last point connects to the first
        if ((a.y > c.y) != (b.y > c.y) && c.x < a.x + double(b.x - a.x) * (c.y - a.y) / (b.y - a.y))
            inside = !inside;
    }
    return inside;
}

void Biome::SetOwnKind(const std::string& kindName, std::optional<float> travelCost, std::optional<float> danger)
{
    if (travelCost && !(*travelCost > 0))
        throw std::invalid_argument("Travelling has to take some time");
    if (danger && !(*danger >= 0 && *danger <= 1))
        throw std::invalid_argument("The chance of an encounter is between 0 and 1");
    ownKindName = kindName;
    ownTravelCost = travelCost;
    ownDanger = danger;
}

const std::string& Biome::GetOwnKindName() const
{
    return ownKindName;
}

std::optional<float> Biome::GetOwnTravelCost() const
{
    return ownTravelCost;
}

std::optional<float> Biome::GetOwnDanger() const
{
    return ownDanger;
}

std::string Biome::KindName() const
{
    return ownKindName.empty() ? ToString(GetKind()) : ownKindName;
}

float Biome::TravelCost() const
{
    return ownTravelCost.value_or(TravelCostMultiplier());
}

float Biome::Danger() const
{
    return ownDanger.value_or(EncounterChance());
}

} // namespace cforge
