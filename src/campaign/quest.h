#ifndef QUEST_H
#define QUEST_H

#include <string>

class Character;

enum class QuestStatus
{
    OPEN,        // nobody accepted it yet
    ACTIVE,
    COMPLETED
};

inline std::string ToString(QuestStatus value)
{
    switch (value)
    {
    case QuestStatus::OPEN: return "Open";
    case QuestStatus::ACTIVE: return "Active";
    case QuestStatus::COMPLETED: return "Completed";
    }
    return "Unknown";
}

class Quest
{
public:
    Quest(const std::string& title, const std::string& description);

    const std::string& GetTitle() const;
    void SetTitle(const std::string& title);
    const std::string& GetDescription() const;
    void SetDescription(const std::string& description);

    QuestStatus GetStatus() const;
    void SetStatus(QuestStatus status);

    // Who has to be defeated to complete the quest. Without a target (nullptr) the players decide
    // themselves when it is done. The Campaign owns the character.
    const Character* GetTarget() const;
    void SetTarget(const Character* target);

private:
    std::string title;
    std::string description;
    QuestStatus status = QuestStatus::OPEN;
    const Character* target = nullptr;
};

#endif // QUEST_H
