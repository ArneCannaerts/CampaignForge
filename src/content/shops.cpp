#include "content/shops.h"

#include <algorithm>
#include <cmath>

namespace cforge
{

int BuyPrice(const Item& item)
{
    return std::max(1, static_cast<int>(std::ceil(item.GetValue())));
}

int SellPrice(const Item& item)
{
    return static_cast<int>(item.GetValue() / 2);
}

} // namespace cforge
