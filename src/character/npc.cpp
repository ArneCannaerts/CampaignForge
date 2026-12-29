#include "character/npc.h"
#include <algorithm>
#include <stdexcept>

namespace cforge
{

NPC::NPC(QObject *parent)
    : Character(parent)
{
}

//quests
bool NPC::IsQuestGiver() const
{
    return questGiver;
}

void NPC::SetQuestGiver(bool q)
{
    if (!q && !quests.empty())
    {
        throw std::logic_error("npc still has quests");
    }
    questGiver = q;
}

bool NPC::HasQuest() const
{
    return !quests.empty();
}

const std::vector<Quest*>& NPC::GetQuests() const
{
    return quests;
}

void NPC::AddQuest(Quest& q)
{
    if (!questGiver)
    {
        throw std::logic_error("npc is not a quest giver");
    }
    quests.push_back(&q);
}

void NPC::RemoveQuest(const Quest& q)
{
    quests.erase(std::remove(quests.begin(), quests.end(), &q), quests.end());
}

//role
const std::string& NPC::GetRole() const
{
    return role;
}

void NPC::SetRole(const std::string& r)
{
    if (locked)
    {
        throw std::logic_error("role is locked");
    }
    role = r;
}

const std::string& NPC::GetGreeting() const
{
    return greeting;
}

void NPC::SetTopics(const std::vector<Topic>& t)
{
    if (std::any_of(t.begin(), t.end(), [](const Topic& topic) { return topic.question.empty() || topic.answer.empty(); }))
        throw std::invalid_argument("Something to ask about needs a question and an answer");
    if (std::any_of(t.begin(), t.end(), [](const Topic& topic) { return topic.needed < 1 || topic.needed > 30; }))
        throw std::invalid_argument("The number to reach is between 1 and 30");
    topics = t;
}

const std::vector<Topic>& NPC::GetTopics() const
{
    return topics;
}

void NPC::SetGreeting(const std::string& text)
{
    greeting = text;
}

//attitude
CharacterAttitude NPC::GetAttitude() const
{
    return attitude;
}

void NPC::SetAttitude(CharacterAttitude a)
{
    attitude = a;
}

bool NPC::IsLocked() const
{
    return locked;
}

void NPC::Lock()
{
    if (!IsComplete())
    {
        throw std::logic_error("npc is incomplete");
    }
    locked = true;
}

bool NPC::IsComplete() const
{
    return Character::IsComplete()
           && !role.empty()
           && attitude != CharacterAttitude::UNSET
           && (!questGiver || !quests.empty());
}

std::string NPC::GetSummary() const
{
    std::string summary = Character::GetSummary() + "\nNPC, role: " + role;

    if (questGiver)
        summary += ", quest giver (" + std::to_string(quests.size()) + " quest(s))";

    return summary;
}

bool NPC::IsHostileTo(const Character& /*other*/) const
{
    // The attitude decides: a hostile NPC is hostile to everyone.
    return attitude == CharacterAttitude::HOSTILE;
}

} // namespace cforge
