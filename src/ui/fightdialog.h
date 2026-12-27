#ifndef FIGHTDIALOG_H
#define FIGHTDIALOG_H

#include <QDialog>
#include <vector>

#include "combat/encounter.h"

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

// A fight, turn by turn. The players choose what they do, the others attack by themselves.
class FightDialog : public QDialog
{
    Q_OBJECT

public:
    // 'fighters' are the living characters that take part, players and opponents
    FightDialog(const std::vector<Character*>& fighters, const Ruleset& rules, QWidget* parent = nullptr);

    bool PlayersWon() const;
    bool PlayersLost() const;   // nobody is standing any more. Not won and not lost = ran away

private:
    void Attack();
    void UseItem();
    void EndTurn();          // the opponents play until it is a player's turn again or the fight is over
    void OpponentsPlay();
    void Refresh();

    Encounter encounter;
    const Ruleset& rules;

    QLabel* turn = nullptr;
    QListWidget* fighters = nullptr;   // in turn order
    QPlainTextEdit* log = nullptr;
    QPushButton* attackButton = nullptr;
    QPushButton* itemButton = nullptr;
    QPushButton* leaveButton = nullptr;
};

#endif // FIGHTDIALOG_H
