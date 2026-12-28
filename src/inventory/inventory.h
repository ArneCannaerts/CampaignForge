
#ifndef INVENTORY_H
#define INVENTORY_H

#include "item.h"
#include <unordered_map>
#include <memory>

namespace cforge
{

class Inventory
{
public:
    Inventory();

    // Vereiste 23: at least 2 copy constructors
    // Deep copy: elke inventory is eigenaar van zijn eigen items, dus een kopie kloont ze allemaal.
    // De items houden hetzelfde ID, zodat een Loadout die ernaar verwijst geldig blijft.
    Inventory(const Inventory& other);
    Inventory& operator=(Inventory other);   // by value: it copies with the copy constructor, then swaps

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

} // namespace cforge

#endif // INVENTORY_H
