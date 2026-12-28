#ifndef DROPTABLE_H
#define DROPTABLE_H

#include <vector>
#include "inventory/item.h"

namespace cforge
{

// One item that can drop, and how likely that is
struct ItemDrop
{
    ItemID item = 0;    // an item in the campaign's item list
    // Vereiste 37: 2 useful unsigned chars or other better usage of memory efficient type
    // Een kans is 1 tot 100 procent (Add() controleert dat), dus een byte is genoeg.
    unsigned char chance = 100;
};

// The items an enemy or a place can drop. It only knows the item IDs, the campaign owns the items.
class DropTable
{
public:
    void Add(ItemID item, int chance);   // chance from 1 to 100, and every item only once
    bool Contains(ItemID item) const;
    const std::vector<ItemDrop>& GetDrops() const;

    std::vector<ItemID> Roll() const;   // rolls the chance of every item, returns the ones that dropped

private:
    std::vector<ItemDrop> drops;
};

} // namespace cforge

#endif // DROPTABLE_H
