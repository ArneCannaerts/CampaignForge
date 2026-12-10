#ifndef QUEST_H
#define QUEST_H

#include <string>

class Quest
{
public:
    Quest(const std::string& title, const std::string& description);

    const std::string& GetTitle() const;
    const std::string& GetDescription() const;

private:
    std::string title;
    std::string description;
};

#endif // QUEST_H
