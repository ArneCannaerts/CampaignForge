#include "character/playercharacter.h"
#include <stdexcept>

namespace cforge
{

PlayerCharacter::PlayerCharacter(QObject *parent)
    : Character(parent)
{
}

const std::string& PlayerCharacter::GetBackstory() const
{
    return backstory;
}

void PlayerCharacter::SetBackstory(const std::string& b)
{
    if (locked)
    {
        throw std::logic_error("backstory is locked");
    }
    backstory = b;
}

bool PlayerCharacter::HasInspiration() const
{
    return inspiration;
}

void PlayerCharacter::SetInspiration(bool i)
{
    inspiration = i;
}

bool PlayerCharacter::IsLocked() const
{
    return locked;
}

void PlayerCharacter::Lock()
{
    if (this->IsComplete())
    {
        locked = true;
        return;
    }
    throw std::logic_error("character is incomplete");
}

bool PlayerCharacter::IsComplete() const
{
    return Character::IsComplete() && backstory != "";
}
std::string PlayerCharacter::GetSummary() const
{
    return Character::GetSummary() + "\nPlayer character" + (inspiration ? ", has inspiration" : "");
}

bool PlayerCharacter::IsHostileTo(const Character& /*other*/) const
{
    // A human decides who the player character fights, so the code never treats it as hostile.
    return false;
}

bool PlayerCharacter::EarnsXp() const
{
    return true;
}

bool PlayerCharacter::HasStats() const
{
    return hasStats;
}

void PlayerCharacter::SetHasStats(bool chosen)
{
    hasStats = chosen;
}

int PlayerCharacter::GetStatPoints() const
{
    return statPoints;
}

void PlayerCharacter::SetStatPoints(int points)
{
    statPoints = points;
}

} // namespace cforge
