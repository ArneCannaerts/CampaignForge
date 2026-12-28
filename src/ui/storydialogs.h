#ifndef STORYDIALOGS_H
#define STORYDIALOGS_H

#include <QIcon>
#include <QPixmap>
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

#include "mechanics/check.h"

namespace cforge
{

class NPC;
class PlayerCharacter;
class Ruleset;

// The windows of the story: making a choice, talking to somebody and rolling for a skill

struct Option
{
    QString text;
    QIcon icon;   // may be empty
};

// Returns the number of the option that was clicked, -1 if the window was closed
int AskChoice(QWidget* parent, const QString& title, const QString& text, const std::vector<Option>& options);

// The same, with the portrait of somebody who says something
int Talk(QWidget* parent, const NPC& npc, const QString& speech, const std::vector<Option>& options);

// A big page in the middle of the screen, to read out loud. The text is html. Returns the number of the
// option that was clicked, just like AskChoice.
int ReadOut(QWidget* parent, const QString& title, const QString& html, const QPixmap& picture,
            const std::vector<Option>& options = {{"Continue", QIcon()}});

// The leader sends every player somewhere: 'now' is where they are, a number in 'places' for each player.
// Returns the new numbers, or nothing if they changed their mind.
std::optional<std::vector<int>> AskPlaces(QWidget* parent, const QString& text, const std::vector<Option>& players,
                                          const std::vector<Option>& places, const std::vector<int>& now);

struct SkillRoll
{
    PlayerCharacter* who;
    bool success;
};

// The players choose who tries it, and that character rolls a d20. Returns nothing if they changed their
// mind, which is only possible when 'canCancel' is true.
std::optional<SkillRoll> RollSkill(QWidget* parent, const QString& title, const QString& story, Skill skill, int needed,
                                   const std::vector<PlayerCharacter*>& characters, const Ruleset& rules, bool canCancel);

} // namespace cforge

#endif // STORYDIALOGS_H
