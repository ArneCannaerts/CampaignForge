
#include "material.h"
#include <stdexcept>

namespace cforge
{

Material::Material(ItemID id)
    : Item{id}
{
}

// Category
MaterialCategory Material::GetCategory() const
{
    return category;
}

void Material::SetCategory(MaterialCategory c)
{
    category = c;
}

// Rarity
MaterialRarity Material::GetRarity() const
{
    return rarity;
}

void Material::SetRarity(MaterialRarity r)
{
    rarity = r;
}

// Crafting
int Material::GetCraftingValue() const
{
    return craftingValue;
}

void Material::SetCraftingValue(int value)
{
    if (value < 0)
        throw std::invalid_argument("Crafting value can't be negative");

    craftingValue = value;
}

// Type
ItemType Material::GetType() const
{
    return ItemType::MATERIAL;
}

std::string Material::GetSummary() const
{
    return Item::GetSummary() + "\n" + ToString(rarity) + " " + ToString(category)
           + " material, crafting value " + std::to_string(craftingValue);
}

std::unique_ptr<Item> Material::Clone() const
{
    return std::make_unique<Material>(*this);
}

} // namespace cforge
