#ifndef NPC_H
#define NPC_H

#include <QObject>
#include <optional>
#include <string>
#include <vector>
#include "character/character.h"
#include "character/character_enums.h"
#include "mechanics/check.h"

namespace cforge
{

class POI;
class Quest;

// Something the players can ask about
struct Topic
{
    std::string question;
    std::string answer;
    POI* place = nullptr;   // they show it on the map of the players, nullptr = nothing. The map owns it.
    // With a skill they only answer after a successful roll of at least 'needed'
    std::optional<Skill> skill = std::nullopt;
    int needed = 12;
    std::string failure = "";   // what they say when the roll fails, may be empty
};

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

    void SetTopics(const std::vector<Topic>& topics);   // throws if a question or answer is empty, or needed is not 1-30
    const std::vector<Topic>& GetTopics() const;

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
    std::vector<Topic> topics;
    CharacterAttitude attitude = CharacterAttitude::UNSET;
    bool questGiver = false;
    bool locked = false;
};

} // namespace cforge

#endif // NPC_H
