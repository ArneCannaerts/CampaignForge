
#ifndef CONSUMABLE_H
#define CONSUMABLE_H

#include "item.h"
#include <memory>
#include <string>
#include <vector>
#include "effect/effect.h"

namespace cforge
{

class Consumable : public Item
{
public:
    explicit Consumable(ItemID id);

    // Vereiste 23: at least 2 copy constructors
    // De effects zijn unique_ptrs en kunnen dus niet zomaar gekopieerd worden. De copy constructor
    // maakt van elk effect een eigen kopie, zodat twee consumables nooit hetzelfde effect delen.
    Consumable(const Consumable& other);
    Consumable& operator=(const Consumable& other) = delete;

    // Type
    ItemType GetType() const override;

    // Duration
    int GetDuration() const;
    void SetDuration(int duration);

    // Uses
    int GetUses() const;
    void SetUses(int uses);

    // Effects (the consumable owns them)
    void AddEffect(std::unique_ptr<Effect> effect);
    void ClearEffects();
    const std::vector<std::unique_ptr<Effect>>& GetEffects() const;

    // Consumption
    // Vereiste 9: useful and correct virtual function
    // Consumable overschrijft de virtuele Item::Use(). Bij een aanroep via een Item-pointer
    // wordt zo automatisch het consumable-gedrag uitgevoerd (uses verminderen). 'override' laat
    // de compiler controleren dat de signatuur klopt.
    void Use(Character& target, const Ruleset& rules) override;
    bool IsConsumed() const override;

    // Summary
    std::string GetSummary() const override;
    std::unique_ptr<Item> Clone() const override;

private:
    int duration = 0;
    int uses = 1;
    std::vector<std::unique_ptr<Effect>> effects;
};

} // namespace cforge

#endif // CONSUMABLE_H
