#ifndef PLAYERCHARACTER_H
#define PLAYERCHARACTER_H

#include <QObject>
#include "character/character.h"

class PlayerCharacter : public Character
{


public:

    ~PlayerCharacter() = default;

    //backstory
    std::string& GetBackstory() const;

    bool HasInspiration() const;

private:
    std::string backstory;
    bool inspiration;
};

#endif // PLAYERCHARACTER_H
