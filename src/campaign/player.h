#ifndef PLAYER_H
#define PLAYER_H

#include "character/playercharacter.h"

class Player
{
public:
    Player();

    PlayerCharacter* GetCharacter() const;   // null until a character is set
    void SetCharacter(PlayerCharacter& c);
    bool HasCharacter() const;

    bool IsComplete() const; //check before campaign starts (a player needs a character before starting the campaign)

private:
    PlayerCharacter* character = nullptr;
};

#endif // PLAYER_H
