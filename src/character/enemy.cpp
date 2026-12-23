#include "character/enemy.h"
#include <stdexcept>
#include "mechanics/ruleset/ruleset.h"

Enemy::Enemy(QObject *parent)
    : Character(parent)
{
}

//ChallangeRating
void Enemy::SetChallangeRating(float cr)
{
    if (cr <= 0.0f)
    {
        throw std::invalid_argument("challenge rating must be above 0");
    }
    challangeRating = cr;
}

float Enemy::GetChallangeRating() const
{
    return challangeRating;
}

//xp
int Enemy::GetXpReward(const Ruleset& rules) const
{
    return rules.XpForChallenge(challangeRating);
}

//damage immunities
void Enemy::AddImmunity(DamageTypes type)
{
    immunities.insert(type);
}

void Enemy::RemoveImmunity(DamageTypes type)
{
    immunities.erase(type);
}

bool Enemy::IsImmuneTo(DamageTypes type) const
{
    return immunities.count(type) > 0;
}

const std::set<DamageTypes>& Enemy::GetImmunities() const
{
    return immunities;
}

bool Enemy::IsComplete() const
{
    return Character::IsComplete() && challangeRating > 0.0f;
}

int Enemy::TakeDamage(const DamageInstance& damage)
{
    if (IsImmuneTo(damage.type))
        return GetHealth();

    return Character::TakeDamage(damage);
}
