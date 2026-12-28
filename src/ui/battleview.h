#ifndef BATTLEVIEW_H
#define BATTLEVIEW_H

#include <QPixmap>
#include <QVariantAnimation>
#include <QWidget>
#include <map>
#include <optional>

#include "combat/attackresult.h"
#include "world/biome.h"

namespace cforge
{

class Character;
class Encounter;

// Shows a fight: the players on the left, their opponents on the right, and every roll of the dice.
// It only draws and tells who was clicked, FightDialog decides what happens.
class BattleView : public QWidget
{
    Q_OBJECT

public:
    // The scenery is the landscape of a biome, or a stone hall without one
    BattleView(const Encounter& encounter, std::optional<BiomeKind> scenery, QWidget* parent = nullptr);

    void SetTarget(const Character* target);
    void Play(const FightEvent& event);        // shows it, and sends Played when it is done
    void ShowNow(const FightEvent& event);     // without moving
    void SetBanner(const QString& text);       // big letters in the middle, for the end of the fight

signals:
    void Played();
    void FighterClicked(const Character* fighter);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    struct Spot
    {
        const Character* fighter;
        QPointF middle;
        double radius;
    };
    std::vector<Spot> GetSpots() const;
    void Finish();   // the health bars go to where they have to be
    void DrawTurnOrder(QPainter& painter) const;
    void DrawFighter(QPainter& painter, const Spot& spot) const;
    void DrawEvent(QPainter& painter, const std::vector<Spot>& spots) const;

    const Encounter& encounter;
    std::optional<BiomeKind> scenery;
    QPixmap background;   // drawn once for every size of the window
    const Character* target = nullptr;
    std::map<const Character*, int> shownHealth;   // runs behind the real health until the hit is shown

    FightEvent event;
    bool hasEvent = false;
    QVariantAnimation animation;
    QString banner;
};

} // namespace cforge

#endif // BATTLEVIEW_H
