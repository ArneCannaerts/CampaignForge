#ifndef RECIPE_H
#define RECIPE_H

#include <vector>

#include "inventory/item.h"

namespace cforge
{

// A material that a recipe asks for: an item of the campaign, and how many of them
struct Ingredient
{
    ItemID item;
    int amount;
};

// What the players can make: an item of the campaign, out of materials that they carry
struct Recipe
{
    ItemID result;
    std::vector<Ingredient> ingredients;
};

} // namespace cforge

#endif // RECIPE_H
