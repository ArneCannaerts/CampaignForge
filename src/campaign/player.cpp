#include "player.h"

namespace cforge
{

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

void Player::SetName(const std::string& n)
{
    name = n;
}

const std::string& Player::GetName() const
{
    return name;
}

bool Player::IsComplete() const
{
    return character != nullptr && character->IsComplete();
}

bool Player::HasPosition() const
{
    return position.has_value();
}

Coordinate Player::GetPosition() const
{
    return position.value_or(Coordinate{0, 0});
}

POI* Player::GetPlace() const
{
    return place;
}

void Player::MoveTo(Coordinate newPosition, POI* newPlace)
{
    position = newPosition;
    place = newPlace;
}

} // namespace cforge
