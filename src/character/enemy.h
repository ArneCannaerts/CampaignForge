#ifndef ENEMY_H
#define ENEMY_H

#include <QObject>
#include <set>
#include "character/character.h"
#include "combat/damage.h"
#include "inventory/droptable.h"

namespace cforge
{

class Ruleset;

class Enemy : public Character
{
    Q_OBJECT

public:
    explicit Enemy(QObject *parent = nullptr);

    //ChallangeRating
    void SetChallangeRating(float cr);   // only accepts cr > 0
    float GetChallangeRating() const;

    //xp (derived from the challenge rating by the ruleset)
    int GetXpReward(const Ruleset& rules) const override;

    //damage immunities
    void AddImmunity(DamageTypes type);
    void RemoveImmunity(DamageTypes type);
    bool IsImmuneTo(DamageTypes type) const;
    const std::set<DamageTypes>& GetImmunities() const;

    //drops (items the enemy can leave behind when it is defeated)
    void SetDrops(const DropTable& drops);
    const DropTable& GetDrops() const;

    //hostility
    bool IsHostileTo(const Character& other) const override;
    bool IsEnemy() const override;   // always true

    // Immune to the damage type: no damage. Otherwise the same as Character::TakeDamage.
    int TakeDamage(const DamageInstance& damage) override;

    std::string GetSummary() const override;

    bool IsComplete() const override;   // Character checks + challenge rating > 0

private:
    float challangeRating = 0.0f;
    std::set<DamageTypes> immunities;
    DropTable drops;
};

} // namespace cforge

#endif // ENEMY_H
