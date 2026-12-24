#include "player.h"

Player::Player() {}

PlayerCharacter* Player::GetCharacter() const
{
    return character;
}

void Player::SetCharacter(PlayerCharacter& c)
{
    character = &c;   // the Campaign owns the character, the player only refers to it
}

bool Player::HasCharacter() const
{
    return character != nullptr;
}

bool Player::IsComplete() const
{
    return character != nullptr && character->IsComplete();
}
