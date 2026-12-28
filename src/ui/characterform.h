#ifndef CHARACTERFORM_H
#define CHARACTERFORM_H

#include <memory>
#include <string>

class QWidget;

namespace cforge
{

class Campaign;
class PlayerCharacter;

// Opens the window where a player makes a character for this campaign. The campaign decides how the
// stats are chosen and which items the character starts with. Returns null if it was cancelled. 'player' gets the real name of who plays it.
std::unique_ptr<PlayerCharacter> CreateCharacterForm(QWidget* parent, const Campaign& campaign, std::string& player);

// Makes a complete character without asking anything: a random race, class, name and backstory, and
// stats that fit the class and the rules of the campaign.
std::unique_ptr<PlayerCharacter> GenerateCharacter(const Campaign& campaign);

} // namespace cforge

#endif // CHARACTERFORM_H
