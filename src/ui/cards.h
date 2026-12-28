#ifndef CARDS_H
#define CARDS_H

#include <QPixmap>
#include <QString>

namespace cforge
{

class Campaign;
class Character;
class Item;
class Quest;
class Ruleset;

// A page about something in the campaign, such as a stat block, with the look of a D&D book
struct Card
{
    QPixmap picture;
    QString html;
};

Card CharacterCard(const Character& character, const Campaign& campaign);   // an NPC or an enemy
Card ItemCard(const Item& item);
Card QuestCard(const Quest& quest, const Campaign& campaign);

// The six ability scores in a row, the modifier large and the score below it
QString StatBoxes(const Character& character, const Ruleset& rules);

QString CardTitle(const QString& text);
QString CardLine();   // the red line between the parts

} // namespace cforge

#endif // CARDS_H
