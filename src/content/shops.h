#ifndef SHOPS_H
#define SHOPS_H

#include "inventory/item.h"

namespace cforge
{

int BuyPrice(const Item& item);    // the price that the editor proposes: the value in whole gold pieces, at least 1
int SellPrice(const Item& item);   // what a shop pays: half the value, rounded down; 0 = no shop wants it

} // namespace cforge

#endif // SHOPS_H
