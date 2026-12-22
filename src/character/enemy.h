#ifndef ENEMY_H
#define ENEMY_H

#include <QObject>
#include <set>
#include "character/character.h"
#include "combat/damage_enums.h"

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
    int GetXpReward(const Ruleset& rules) const;

    //damage immunities
    void AddImmunity(DamageTypes type);
    void RemoveImmunity(DamageTypes type);
    bool IsImmuneTo(DamageTypes type) const;
    const std::set<DamageTypes>& GetImmunities() const;

    bool IsComplete() const override;   // Character checks + challenge rating > 0

private:
    float challangeRating = 0.0f;
    std::set<DamageTypes> immunities;
};

#endif // ENEMY_H