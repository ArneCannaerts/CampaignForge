#include "inventory/droptable.h"
#include <stdexcept>
#include "mechanics/dice/dice.h"

namespace cforge
{

void DropTable::Add(ItemID item, int chance)
{
    if (chance < 1 || chance > 100)
        throw std::invalid_argument("A drop chance must be between 1 and 100 percent");
    if (Contains(item))
        throw std::invalid_argument("This item is already in the drops");

    drops.push_back({item, static_cast<unsigned char>(chance)});
}

bool DropTable::Contains(ItemID item) const
{
    for (const ItemDrop& drop : drops)
    {
        if (drop.item == item)
            return true;
    }
    return false;
}

const std::vector<ItemDrop>& DropTable::GetDrops() const
{
    return drops;
}

std::vector<ItemID> DropTable::Roll() const
{
    std::vector<ItemID> dropped;
    for (const ItemDrop& drop : drops)
    {
        if (Dice::RollDice(DiceTypes::D100) <= drop.chance)
            dropped.push_back(drop.item);
    }
    return dropped;
}

} // namespace cforge
