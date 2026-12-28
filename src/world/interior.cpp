#include "world/interior.h"

namespace cforge
{

Interior::Interior(const std::string& name, Coordinate position, const POI* parent, InteriorKind type)
    : POI{name, position, nullptr}
    , type{type}
{
    SetParent(parent);
}

InteriorKind Interior::GetType() const
{
    return type;
}

std::string Interior::Describe() const
{
    std::string text = GetName() + ": " + ToString(type);
    if (GetParent() != nullptr)
        text += " in " + GetParent()->GetName();
    if (CountEnemies() > 0)
        text += ", " + std::to_string(CountEnemies()) + " enemies are here";
    return text + ".";
}

bool Interior::IsSafeToRest() const
{
    return CountEnemies() == 0;
}

POIKind Interior::GetKind() const
{
    return POIKind::INTERIOR;
}

} // namespace cforge
