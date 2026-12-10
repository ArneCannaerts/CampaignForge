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
