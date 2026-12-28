
#ifndef MATERIAL_H
#define MATERIAL_H

#include "item.h"
#include <string>

namespace cforge
{

enum class MaterialCategory
{
    METAL,
    WOOD,
    STONE,
    LEATHER,
    CLOTH,
    HERB,
    MONSTER_PART,
    GEMSTONE,
    OTHER
};

enum class MaterialRarity
{
    COMMON,
    UNCOMMON,
    RARE,
    EPIC,
    LEGENDARY
};

inline std::string ToString(MaterialCategory value)
{
    switch (value)
    {
    case MaterialCategory::METAL: return "Metal";
    case MaterialCategory::WOOD: return "Wood";
    case MaterialCategory::STONE: return "Stone";
    case MaterialCategory::LEATHER: return "Leather";
    case MaterialCategory::CLOTH: return "Cloth";
    case MaterialCategory::HERB: return "Herb";
    case MaterialCategory::MONSTER_PART: return "Monster part";
    case MaterialCategory::GEMSTONE: return "Gemstone";
    case MaterialCategory::OTHER: return "Other";
    }
    return "Unknown";
}

inline std::string ToString(MaterialRarity value)
{
    switch (value)
    {
    case MaterialRarity::COMMON: return "Common";
    case MaterialRarity::UNCOMMON: return "Uncommon";
    case MaterialRarity::RARE: return "Rare";
    case MaterialRarity::EPIC: return "Epic";
    case MaterialRarity::LEGENDARY: return "Legendary";
    }
    return "Unknown";
}

class Material : public Item
{
public:
    explicit Material(ItemID id);

    // Type
    ItemType GetType() const override;

    // Summary
    std::string GetSummary() const override;
    std::unique_ptr<Item> Clone() const override;

    // Category
    MaterialCategory GetCategory() const;
    void SetCategory(MaterialCategory category);

    // Rarity
    MaterialRarity GetRarity() const;
    void SetRarity(MaterialRarity rarity);

    // Crafting
    int GetCraftingValue() const;
    void SetCraftingValue(int value);

private:
    MaterialCategory category = MaterialCategory::OTHER;
    MaterialRarity rarity = MaterialRarity::COMMON;
    int craftingValue = 0;
};

} // namespace cforge

#endif // MATERIAL_H
