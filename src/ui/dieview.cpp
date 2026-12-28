#include "ui/dieview.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace cforge
{

void DrawDie(QPainter& p, QPointF middle, double radius, int number, double spin, const QColor& color)
{
    // Seen from above, a d20 is a hexagon with one big triangle in the middle
    auto corner = [&](double distance, double degrees)
    {
        const double angle = qDegreesToRadians(degrees + spin);
        return middle + QPointF(std::sin(angle), -std::cos(angle)) * distance;
    };
    const QPen line(QColor("#2a180d"), radius / 22, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.save();
    p.setPen(line);
    for (int i = 0; i < 3; i++)
    {
        const QPointF inner = corner(radius * 0.62, i * 120);
        const QPointF nextInner = corner(radius * 0.62, (i + 1) * 120);
        const QPointF outer = corner(radius, i * 120);
        const QPointF side = corner(radius, i * 120 + 60);
        const QPointF nextOuter = corner(radius, (i + 1) * 120);
        p.setBrush(color.darker(115 + 18 * i));
        p.drawPolygon(QPolygonF({outer, side, inner}));
        p.setBrush(color.darker(125 + 18 * i));
        p.drawPolygon(QPolygonF({inner, side, nextInner}));
        p.setBrush(color.darker(140 + 12 * i));
        p.drawPolygon(QPolygonF({side, nextOuter, nextInner}));
    }
    p.setBrush(color.lighter(108));
    p.drawPolygon(QPolygonF({corner(radius * 0.62, 0), corner(radius * 0.62, 120), corner(radius * 0.62, 240)}));

    QFont font = p.font();
    font.setBold(true);
    font.setPixelSize(qRound(radius * 0.42));
    p.setFont(font);
    p.setPen(QColor("#fff6dc"));
    p.drawText(QRectF(middle.x() - radius, middle.y() - radius * 0.92, 2 * radius, 2 * radius), Qt::AlignCenter,
               QString::number(number));
    p.restore();
}

void DrawRollingDie(QPainter& p, QPointF middle, double radius, const Check& check, double progress)
{
    const bool lies = progress >= 1;
    QColor color("#7a2a20");
    if (lies)
        color = check.success ? QColor("#4c7a34") : QColor("#8c3a2a");
    if (lies && check.roll == 20)
        color = QColor("#c08a1e");

    // It turns slower and slower, and shows another number a few times on the way
    const double left = 1 - progress;
    const int number = lies ? check.roll : 1 + (check.roll * 7 + static_cast<int>(progress * 14) * 11) % 20;
    DrawDie(p, middle, radius * (1 + 0.25 * left), number, 720 * left * left, color);
    if (lies && check.otherRoll > 0)   // the second die with advantage or disadvantage, that doesn't count
    {
        p.setOpacity(0.55);
        DrawDie(p, middle + QPointF(radius * 1.35, radius * 0.45), radius * 0.5, check.otherRoll, 0, QColor("#6b5a48"));
        p.setOpacity(1);
    }
}

bool Speed::fast = false;

bool Speed::IsFast()
{
    return fast;
}

void Speed::SetFast(bool f)
{
    fast = f;
}

int Speed::Milliseconds(int normal)
{
    return fast ? 0 : normal;
}

DieView::DieView(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(260, 150);
    animation.setStartValue(0.0);
    animation.setEndValue(1.0);
    connect(&animation, &QVariantAnimation::valueChanged, this, [this]() { update(); });
    connect(&animation, &QVariantAnimation::finished, this, &DieView::Landed);
    check.roll = 20;
}

void DieView::Roll(const Check& newCheck)
{
    check = newCheck;
    animation.setDuration(Speed::Milliseconds(900));
    animation.start();
}

void DieView::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QPointF middle(width() / 2.0, height() / 2.0);
    if (check.needed == 0)   // nothing was rolled yet
        DrawDie(p, middle, 56, 20, 0, QColor("#7a2a20"));
    else
        DrawRollingDie(p, middle, 56, check, animation.currentValue().toDouble());
}

} // namespace cforge
