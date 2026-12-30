#include "world/shop.h"

#include <set>
#include <stdexcept>

namespace cforge
{

Shop::Shop(const std::string& name, Coordinate position, const Biome* biome)
    : POI{name, position, biome}
{
}

void Shop::SetWares(const std::vector<Ware>& list)
{
    std::set<ItemID> items;
    for (const Ware& ware : list)
    {
        if (ware.price < 0)
            throw std::invalid_argument("A price can't be below 0");
        if (!items.insert(ware.item).second)
            throw std::invalid_argument("A shop sells every item only once");
    }
    wares = list;
}

const std::vector<Ware>& Shop::GetWares() const
{
    return wares;
}

std::string Shop::Describe() const
{
    std::string text = GetName() + ": Shop";
    if (GetParent() != nullptr)
        text += " in " + GetParent()->GetName();
    if (CountEnemies() > 0)
        text += ", " + std::to_string(CountEnemies()) + " enemies are here";
    return text + ".";
}

bool Shop::IsSafeToRest() const
{
    return GetParent() != nullptr && CountEnemies() == 0;   // out in the world you sleep in the open
}

POIKind Shop::GetKind() const
{
    return POIKind::SHOP;
}

} // namespace cforge
