
#ifndef CONSUMABLE_H
#define CONSUMABLE_H

#include "item.h"
#include <string>

class Consumable : public Item
{
public:
    explicit Consumable(ItemID id);

    // Type
    ItemType GetType() const override;

    // Duration
    int GetDuration() const;
    void SetDuration(int duration);

    // Uses
    int GetUses() const;
    void SetUses(int uses);

    // Consumption
    // Vereiste 9: useful and correct virtual function
    // Consumable overschrijft de virtuele Item::Use(). Bij een aanroep via een Item-pointer
    // wordt zo automatisch het consumable-gedrag uitgevoerd (uses verminderen). 'override' laat
    // de compiler controleren dat de signatuur klopt.
    void Use(Character& target) override;
    bool IsConsumed() const;

    // Summary
    std::string GetSummary() const override;

private:
    int duration = 0;
    int uses = 1;
};

#endif // CONSUMABLE_H
