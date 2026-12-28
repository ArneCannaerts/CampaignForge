#ifndef QUEST_H
#define QUEST_H

#include <string>
#include <vector>

#include "inventory/item.h"

namespace cforge
{

class Character;
class EnemyGroup;
class POI;

enum class QuestStatus
{
    OPEN,        // nobody accepted it yet
    ACTIVE,
    RETURNING,   // the goal is reached, the players still have to go back to who gave it
    COMPLETED
};

inline std::string ToString(QuestStatus value)
{
    switch (value)
    {
    case QuestStatus::OPEN: return "Open";
    case QuestStatus::ACTIVE: return "Active";
    case QuestStatus::RETURNING: return "Returning";
    case QuestStatus::COMPLETED: return "Completed";
    }
    return "Unknown";
}

// What the players have to do
enum class QuestGoal
{
    PLAYERS_DECIDE,   // they say themselves when it is done
    DEFEAT,
    OBTAIN_ITEM,
    SEARCH_PLACE
};

inline std::string ToString(QuestGoal value)
{
    switch (value)
    {
    case QuestGoal::PLAYERS_DECIDE: return "The players decide when it is done";
    case QuestGoal::DEFEAT: return "Defeat someone";
    case QuestGoal::OBTAIN_ITEM: return "Obtain an item";
    case QuestGoal::SEARCH_PLACE: return "Search a place";
    }
    return "Unknown";
}

class Quest
{
public:
    Quest(const std::string& title, const std::string& description);
    // Vereiste 26: constructor forwarding
    // Een nieuwe quest uit de editor heeft nog geen beschrijving. Deze constructor stuurt door naar
    // de constructor hierboven, zodat de leden maar op een plaats geinitialiseerd worden.
    explicit Quest(const std::string& title);

    const std::string& GetTitle() const;
    void SetTitle(const std::string& title);
    const std::string& GetDescription() const;
    void SetDescription(const std::string& description);

    QuestStatus GetStatus() const;
    void SetStatus(QuestStatus status);

    // Setting one goal clears the other ones. The Campaign owns everything the quest refers to.
    QuestGoal GetGoal() const;
    void ClearGoal();   // the players decide
    void SetTargets(const std::vector<const Character*>& targets);   // all of them have to be defeated
    const std::vector<const Character*>& GetTargets() const;
    void SetTargetGroup(const EnemyGroup* group);   // becomes real targets when the campaign starts
    const EnemyGroup* GetTargetGroup() const;
    void SetItem(ItemID item);
    ItemID GetItem() const;
    void SetPlace(const POI* place);
    const POI* GetPlace() const;

    // The players have to go back to who gave the quest. An item they had to find is handed over.
    bool MustReturn() const;
    void SetMustReturn(bool mustReturn);

    // A quest that only appears when the players completed all of these. Then it either starts by itself, as
    // the next chapter of the story, or somebody can give it.
    void SetAfter(const std::vector<const Quest*>& quests);   // throws if they already wait for this one
    const std::vector<const Quest*>& GetAfter() const;
    bool IsAvailable() const;     // are those completed?
    bool StartsByItself() const;
    void SetStartsByItself(bool startsByItself);

    // What the players read when they completed it, may be empty
    const std::string& GetEnding() const;
    void SetEnding(const std::string& text);

private:
    std::string title;
    std::string description;
    QuestStatus status = QuestStatus::OPEN;
    QuestGoal goal = QuestGoal::PLAYERS_DECIDE;
    std::vector<const Character*> targets;
    const EnemyGroup* targetGroup = nullptr;
    ItemID item = 0;
    const POI* place = nullptr;
    bool mustReturn = false;
    std::vector<const Quest*> after;   // the Campaign owns them
    bool startsByItself = false;
    std::string ending;

    bool WaitsFor(const Quest& quest) const;   // also through other quests
};

} // namespace cforge

#endif // QUEST_H
