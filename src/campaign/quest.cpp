#include "campaign/quest.h"

#include <algorithm>
#include <stdexcept>

namespace cforge
{

Quest::Quest(const std::string& title, const std::string& description)
    : title(title), description(description)
{
}

Quest::Quest(const std::string& title)
    : Quest(title, "")
{
}

const std::string& Quest::GetTitle() const
{
    return title;
}

const std::string& Quest::GetDescription() const
{
    return description;
}

void Quest::SetTitle(const std::string& t)
{
    title = t;
}

void Quest::SetDescription(const std::string& d)
{
    description = d;
}

QuestStatus Quest::GetStatus() const
{
    return status;
}

void Quest::SetStatus(QuestStatus s)
{
    status = s;
}

QuestGoal Quest::GetGoal() const
{
    return goal;
}

void Quest::ClearGoal()
{
    goal = QuestGoal::PLAYERS_DECIDE;
    targets.clear();
    targetGroup = nullptr;
    item = 0;
    place = nullptr;
}

void Quest::SetTargets(const std::vector<const Character*>& t)
{
    ClearGoal();
    goal = QuestGoal::DEFEAT;
    targets = t;
}

const std::vector<const Character*>& Quest::GetTargets() const
{
    return targets;
}

void Quest::SetTargetGroup(const EnemyGroup* group)
{
    ClearGoal();
    goal = QuestGoal::DEFEAT;
    targetGroup = group;
}

const EnemyGroup* Quest::GetTargetGroup() const
{
    return targetGroup;
}

void Quest::SetItem(ItemID i)
{
    ClearGoal();
    goal = QuestGoal::OBTAIN_ITEM;
    item = i;
}

ItemID Quest::GetItem() const
{
    return item;
}

void Quest::SetPlace(const POI* p)
{
    ClearGoal();
    goal = QuestGoal::SEARCH_PLACE;
    place = p;
}

const POI* Quest::GetPlace() const
{
    return place;
}

bool Quest::MustReturn() const
{
    return mustReturn;
}

void Quest::SetMustReturn(bool r)
{
    mustReturn = r;
}

bool Quest::WaitsFor(const Quest& quest) const
{
    return std::any_of(after.begin(), after.end(), [&quest](const Quest* q) { return q == &quest || q->WaitsFor(quest); });
}

void Quest::SetAfter(const std::vector<const Quest*>& quests)
{
    for (const Quest* q : quests)
    {
        if (q == this || q->WaitsFor(*this))
            throw std::invalid_argument("\"" + q->GetTitle() + "\" already waits for \"" + title + "\", so they would wait for each other");
    }
    after = quests;
}

const std::vector<const Quest*>& Quest::GetAfter() const
{
    return after;
}

bool Quest::IsAvailable() const
{
    return std::all_of(after.begin(), after.end(), [](const Quest* q) { return q->GetStatus() == QuestStatus::COMPLETED; });
}

bool Quest::StartsByItself() const
{
    return startsByItself;
}

void Quest::SetStartsByItself(bool starts)
{
    startsByItself = starts;
}

const std::string& Quest::GetEnding() const
{
    return ending;
}

void Quest::SetEnding(const std::string& text)
{
    ending = text;
}

} // namespace cforge
