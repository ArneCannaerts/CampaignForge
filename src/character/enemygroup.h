#ifndef ENEMYGROUP_H
#define ENEMYGROUP_H

#include <string>
#include <vector>

namespace cforge
{

class Enemy;

struct GroupMember
{
    const Enemy* enemy = nullptr;
    int amount = 1;
};

// A group of enemies, for example 10 goblins and 1 orc. It only refers to the enemies, the campaign
// owns them. When a campaign starts, Campaign::SpawnGroups makes a real enemy for each of them.
class EnemyGroup
{
public:
    explicit EnemyGroup(const std::string& name);

    const std::string& GetName() const;
    void SetName(const std::string& name);   // must not be empty

    void SetAmount(const Enemy& enemy, int amount);   // 0 takes the enemy out of the group
    int GetAmount(const Enemy& enemy) const;
    const std::vector<GroupMember>& GetMembers() const;
    int CountEnemies() const;

private:
    std::string name;
    std::vector<GroupMember> members;
};

} // namespace cforge

#endif // ENEMYGROUP_H
