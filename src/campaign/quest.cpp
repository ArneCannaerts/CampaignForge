#include "campaign/quest.h"

Quest::Quest(const std::string& title, const std::string& description)
    : title(title), description(description)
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

const Character* Quest::GetTarget() const
{
    return target;
}

void Quest::SetTarget(const Character* t)
{
    target = t;
}
