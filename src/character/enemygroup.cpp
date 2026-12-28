#include "character/enemygroup.h"

#include <algorithm>
#include <stdexcept>

namespace cforge
{

EnemyGroup::EnemyGroup(const std::string& name)
{
    SetName(name);
}

const std::string& EnemyGroup::GetName() const
{
    return name;
}

void EnemyGroup::SetName(const std::string& n)
{
    if (n.empty())
        throw std::invalid_argument("A group needs a name");

    name = n;
}

void EnemyGroup::SetAmount(const Enemy& enemy, int amount)
{
    if (amount < 0)
        throw std::invalid_argument("An amount can't be negative");

    members.erase(std::remove_if(members.begin(), members.end(),
                                 [&enemy](const GroupMember& m) { return m.enemy == &enemy; }),
                  members.end());
    if (amount > 0)
        members.push_back({&enemy, amount});
}

int EnemyGroup::GetAmount(const Enemy& enemy) const
{
    for (const GroupMember& m : members)
    {
        if (m.enemy == &enemy)
            return m.amount;
    }
    return 0;
}

const std::vector<GroupMember>& EnemyGroup::GetMembers() const
{
    return members;
}

int EnemyGroup::CountEnemies() const
{
    int total = 0;
    for (const GroupMember& m : members)
        total += m.amount;
    return total;
}

} // namespace cforge
