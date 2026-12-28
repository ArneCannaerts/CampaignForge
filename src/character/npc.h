#ifndef NPC_H
#define NPC_H

#include <QObject>
#include <string>
#include <vector>
#include "character/character.h"
#include "character/character_enums.h"

namespace cforge
{

class Quest;

class NPC : public Character
{
    Q_OBJECT

public:
    explicit NPC(QObject *parent = nullptr);

    //quests (the Campaign owns the quests, the NPC only refers to them)
    bool IsQuestGiver() const;
    void SetQuestGiver(bool q);
    bool HasQuest() const;
    const std::vector<Quest*>& GetQuests() const;
    void AddQuest(Quest& q);
    void RemoveQuest(const Quest& q);

    //role
    const std::string& GetRole() const;
    void SetRole(const std::string& r);

    //what they say when the players start talking, may be empty
    const std::string& GetGreeting() const;
    void SetGreeting(const std::string& text);

    //attitude
    CharacterAttitude GetAttitude() const;
    void SetAttitude(CharacterAttitude a);
    bool IsHostileTo(const Character& other) const override;

    bool IsLocked() const;
    void Lock();

    std::string GetSummary() const override;

    bool IsComplete() const override;

private:
    std::vector<Quest*> quests;   // non-owning, the Campaign owns every Quest
    std::string role = "";
    std::string greeting = "";
    CharacterAttitude attitude = CharacterAttitude::UNSET;
    bool questGiver = false;
    bool locked = false;
};

} // namespace cforge

#endif // NPC_H
