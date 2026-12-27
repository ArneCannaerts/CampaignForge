
#ifndef INVENTORY_H
#define INVENTORY_H

#include "item.h"
#include <unordered_map>
#include <memory>

class Inventory
{
public:
    Inventory();

    float CalcWeight() const;
    float GetMaxWeight() const;
    void SetMaxWeight(float w);
    bool IsOverWeight() const;

    bool AddItem(std::unique_ptr<Item> item);
    void RemoveItem(ItemID id);
    [[nodiscard]] std::unique_ptr<Item> TakeItem(ItemID id);   // caller becomes the owner

    const Item* GetItem(ItemID id) const;
    Item* GetItem(ItemID id);
    ItemID NextItemID() const;   // an ID that is still free in this inventory
    const std::unordered_map<ItemID, std::unique_ptr<Item>>& GetItems() const;   // read-only view of everything in the bag

private:
    // Vereiste 5: useful and correct polymorphism (explain why)
    // Polymorfisme: een en dezelfde map bewaart Weapons, Armors, Consumables enzovoort als Item-
    // pointers. Code zoals CalcWeight() kan zo over alle items lopen zonder het exacte type te
    // kennen.
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition (owns): de Inventory is eigenaar van zijn items via unique_ptr. Wordt de
    // Inventory verwijderd, dan worden alle items automatisch mee verwijderd.
    std::unordered_map<ItemID, std::unique_ptr<Item>> items;
    float maxWeight = 0.0f;
};

#endif // INVENTORY_H
