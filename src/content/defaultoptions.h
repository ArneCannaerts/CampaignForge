#ifndef DEFAULTOPTIONS_H
#define DEFAULTOPTIONS_H

#include <memory>
#include <string>
#include <vector>

#include "character/character_enums.h"
#include "inventory/item.h"

namespace cforge
{

// The options you can pick from in the dropdowns of a standard campaign.
// To add one, add it to the list in the .cpp.

std::vector<std::string> DefaultItemNames(ItemType type);   // sorted by name
std::unique_ptr<Item> CreateDefaultItem(const std::string& name, ItemID id);   // throws if the name is unknown

struct DefaultEnemy
{
    std::string name;
    CharacterRace race;
    CharacterClass characterClass;
    float challengeRating;
    int health;
    int strength;
    int dexterity;
    int intelligence;
    std::string weapon;   // the name of a default item
};
const std::vector<DefaultEnemy>& DefaultEnemies();

const std::vector<std::string>& DefaultNpcRoles();

} // namespace cforge

#endif // DEFAULTOPTIONS_H
