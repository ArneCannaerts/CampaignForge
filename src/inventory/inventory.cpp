
#include "inventory.h"
#include <stdexcept>
#include <utility>

namespace cforge
{

// Vereiste 21: at least 2 default constructors
// Een nieuw character begint met een lege inventory: geen items en maxWeight 0. Er zijn geen
// argumenten nodig.
Inventory::Inventory() = default;

Inventory::Inventory(const Inventory& other)
    : maxWeight{other.maxWeight}
{
    for (const auto& [id, item] : other.items)
        items.emplace(id, item->Clone());
}

Inventory& Inventory::operator=(Inventory other)
{
    items.swap(other.items);
    maxWeight = other.maxWeight;
    return *this;
}

// Vereiste 29: useful member function
// CalcWeight() telt het gewicht van alle items in deze inventory op. Het character-scherm toont zo
// hoeveel je draagt.
float Inventory::CalcWeight() const
{
    float totalWeight = 0.0f;

    for (const auto& item : items)
    {
        totalWeight += item.second->GetWeight();
    }

    return totalWeight;
}

float Inventory::GetMaxWeight() const
{
    return maxWeight;
}

void Inventory::SetMaxWeight(float w)
{
    if (w < 0.0f)
        throw std::invalid_argument("Max weight can't be negative");

    maxWeight = w;
}

bool Inventory::IsOverWeight() const
{
    return CalcWeight() > maxWeight;
}

bool Inventory::AddItem(std::unique_ptr<Item> item)
{
    if (!item)
        return false;

    ItemID id = item->GetID();

    auto result = items.emplace(id, std::move(item));

    return result.second;
}

void Inventory::RemoveItem(ItemID id)
{
    items.erase(id);
}

// Vereiste 10: no mistake in object-oriented programming
// Eigenaarschap is duidelijk: TakeItem verplaatst (std::move) het item uit de inventory naar de
// aanroeper in plaats van te kopieren of een raw pointer terug te geven. Zo zijn er geen dubbele
// eigenaars of dangling pointers.
std::unique_ptr<Item> Inventory::TakeItem(ItemID id)
{
    auto it = items.find(id);

    if (it == items.end())
        return nullptr;

    auto item = std::move(it->second);   // take ownership first...
    items.erase(it);                     // ...then remove the now-empty entry
    return item;
}

const Item* Inventory::GetItem(ItemID id) const
{
    auto it = items.find(id);

    if (it == items.end())
        return nullptr;

    return it->second.get();
}

Item* Inventory::GetItem(ItemID id)
{
    auto it = items.find(id);
    return it == items.end() ? nullptr : it->second.get();
}

ItemID Inventory::NextItemID() const
{
    ItemID next = 1;
    while (items.count(next) > 0)
        ++next;
    return next;
}

const std::unordered_map<ItemID, std::unique_ptr<Item>>& Inventory::GetItems() const
{
    return items;
}

} // namespace cforge
