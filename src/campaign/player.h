#ifndef PLAYER_H
#define PLAYER_H

#include <optional>
#include <string>

#include "character/playercharacter.h"
#include "world/area.h"

namespace cforge
{

class POI;

class Player
{
public:
    Player();

    PlayerCharacter* GetCharacter() const;   // null until a character is set
    void SetCharacter(PlayerCharacter& c);
    bool HasCharacter() const;

    void SetName(const std::string& name);   // the real name of who plays, may be empty
    const std::string& GetName() const;

    // Where this player is. The group can split up, so everybody has their own spot on the map of the
    // world. The place is what they are in: a town, or a room somewhere inside it (nullptr = the wild).
    bool HasPosition() const;   // false until the campaign is played
    Coordinate GetPosition() const;
    POI* GetPlace() const;
    void MoveTo(Coordinate position, POI* place);

    bool IsComplete() const; //check before campaign starts (a player needs a character before starting the campaign)

private:
    PlayerCharacter* character = nullptr;
    std::string name;
    std::optional<Coordinate> position;
    POI* place = nullptr;   // belongs to the map of the campaign
};

} // namespace cforge

#endif // PLAYER_H
