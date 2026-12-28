#ifndef FIGHTDIALOG_H
#define FIGHTDIALOG_H

#include <map>
#include <optional>
#include <vector>

#include "combat/encounter.h"
#include "ui/panel.h"
#include "world/biome.h"

class QHBoxLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace cforge
{

class BattleView;

// Who was caught off guard when the fight began. They do nothing in the first round.
enum class Surprise
{
    NOBODY,
    PLAYERS,
    OPPONENTS
};

// A fight, turn by turn. The players choose what they do, the others play by themselves.
class FightDialog : public Panel
{
    Q_OBJECT

public:
    // 'fighters' are the living characters that take part, players and opponents. The scenery is the
    // biome where they fight, or nothing for inside a building. 'playedBy' has the names of the real players.
    FightDialog(const std::vector<Character*>& fighters, const Ruleset& rules, std::optional<BiomeKind> scenery,
                Surprise surprise, const std::map<const Character*, QString>& playedBy, QWidget* parent = nullptr);

    bool PlayersWon() const;
    bool PlayersLost() const;   // nobody is standing any more. Not won and not lost = ran away

protected:
    void reject() override;

private:
    void Attack();
    void Use(const Ability& ability, Character* target);
    void UseItem();
    void Advance();       // shows what happened and lets the opponents play, until a player has to choose
    void FinishFight();
    void Refresh();       // the buttons of who has the turn
    void AddAbilityButton(const Ability& ability);
    QPushButton* AddButton(QHBoxLayout* row, const QString& text, const QString& hint, bool enabled);
    Character* PickedTarget() const;   // the opponent that was clicked, or the first one who is still standing

    Encounter encounter;
    const Ruleset& rules;
    std::map<const Character*, QString> playedBy;
    QString NameOf(const Character& character) const;   // "Tim (Nyx)"
    std::vector<FightEvent> waiting;   // happened, but not shown yet
    bool isShowing = false;            // the view is busy with one
    QString shown;                     // the text of that one
    bool isOver = false;
    Character* target = nullptr;

    BattleView* view = nullptr;
    QLabel* turn = nullptr;
    QHBoxLayout* actionRow = nullptr;
    QHBoxLayout* bonusRow = nullptr;
    QPlainTextEdit* log = nullptr;
    QPushButton* endTurnButton = nullptr;
    QPushButton* leaveButton = nullptr;
};

} // namespace cforge

#endif // FIGHTDIALOG_H
