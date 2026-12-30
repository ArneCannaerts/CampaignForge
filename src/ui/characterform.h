#ifndef CHARACTERFORM_H
#define CHARACTERFORM_H

#include <QString>
#include <memory>
#include <string>

class QWidget;

namespace cforge
{

class Campaign;
class Character;
class PlayerCharacter;
class Ruleset;

// Opens the window where a player makes a character for this campaign. The campaign decides how the
// stats are chosen and which items the character starts with. Returns null if it was cancelled. 'player' gets the real name of who plays it,
// without 'player' the character is made outside a campaign: no real name and no stats yet.
std::unique_ptr<PlayerCharacter> CreateCharacterForm(QWidget* parent, const Campaign& campaign, std::string* player);

// Makes a complete character without asking anything: a random race, class, name and backstory, and
// stats that fit the class and the rules of the campaign.
std::unique_ptr<PlayerCharacter> GenerateCharacter(const Campaign& campaign);

// The window where a player chooses the stats by the rules of this campaign, for a character that was
// made outside one. False if it was cancelled.
bool ChooseStats(QWidget* parent, PlayerCharacter& character, const Campaign& campaign);

// Lets the player put the stat points of new levels into the stats
void SpendStatPoints(QWidget* parent, PlayerCharacter& character, const Ruleset& rules);

// Gives the character the items that new characters of this campaign start with, and lets them wear them
void GiveStartingItems(PlayerCharacter& character, const Campaign& campaign);

// Asks a new name. True if the character was renamed.
bool RenameCharacter(QWidget* parent, Character& character);

// The folder with the characters that can be used in every campaign (saves/characters)
QString CharactersFolder();

// Saves the character in that folder, asks first if it would replace one. True if it was saved.
bool SaveToMyCharacters(QWidget* parent, const PlayerCharacter& character);

// Asks for an exported character (or a .cfchar file) and copies it into that folder. Returns the copy, empty if nothing was imported.
QString ImportCharacterFile(QWidget* parent);

} // namespace cforge

#endif // CHARACTERFORM_H
