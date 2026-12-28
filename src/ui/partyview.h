#ifndef PARTYVIEW_H
#define PARTYVIEW_H

#include <QString>
#include <QWidget>
#include <vector>

namespace cforge
{

class PlayerCharacter;
class Ruleset;

// One card for every player: the portrait, health, armor class and level. Click on it for the rest.
class PartyView : public QWidget
{
    Q_OBJECT

public:
    struct Member
    {
        const PlayerCharacter* character;
        QString player;   // the name of the person who plays, may be empty
        QString place;    // where they are
        bool isLeader = false;
        bool hasTurn = false;
        bool isDone = false;   // had a turn in this round
    };

    explicit PartyView(QWidget* parent = nullptr);
    void Show(const std::vector<Member>& members, const Ruleset& rules);

signals:
    void Clicked(int row);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    std::vector<Member> members;
    const Ruleset* rules = nullptr;   // belongs to the campaign, just like the characters
};

} // namespace cforge

#endif // PARTYVIEW_H
