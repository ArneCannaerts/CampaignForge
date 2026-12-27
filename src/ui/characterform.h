#ifndef CHARACTERFORM_H
#define CHARACTERFORM_H

#include <memory>

class Campaign;
class PlayerCharacter;
class QWidget;

// Opens the window where a player makes a character for this campaign. The campaign decides how the
// stats are chosen and which items the character starts with. Returns null if it was cancelled.
std::unique_ptr<PlayerCharacter> CreateCharacterForm(QWidget* parent, const Campaign& campaign);

#endif // CHARACTERFORM_H
