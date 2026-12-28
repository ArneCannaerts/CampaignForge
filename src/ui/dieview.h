#ifndef DIEVIEW_H
#define DIEVIEW_H

#include <QVariantAnimation>
#include <QWidget>

#include "mechanics/check.h"

class QPainter;

namespace cforge
{

// Draws a d20 with a number on it. 'spin' is 0 when it lies still.
void DrawDie(QPainter& painter, QPointF middle, double radius, int number, double spin, const QColor& color);

// The number and color of a die while it rolls: 'progress' goes from 0 to 1, then it shows the real roll
void DrawRollingDie(QPainter& painter, QPointF middle, double radius, const Check& check, double progress);

// How long everything that moves takes. The players can turn it off in a fight.
class Speed
{
public:
    static bool IsFast();
    static void SetFast(bool fast);
    static int Milliseconds(int normal);   // 0 when it is fast

private:
    static bool fast;
};

// A d20 that rolls and then shows the result. Used for skill checks.
class DieView : public QWidget
{
    Q_OBJECT

public:
    explicit DieView(QWidget* parent = nullptr);
    void Roll(const Check& check);

signals:
    void Landed();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    Check check;
    QVariantAnimation animation;
};

} // namespace cforge

#endif // DIEVIEW_H
