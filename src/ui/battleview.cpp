#include "ui/battleview.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QtMath>
#include <algorithm>

#include "character/character.h"
#include "combat/encounter.h"
#include "ui/dieview.h"
#include "ui/mapview.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"

namespace cforge
{

static constexpr int ORDER_HEIGHT = 58;   // the strip with the turn order
static constexpr double LANDS = 0.45;     // the part of the animation in which the die rolls

BattleView::BattleView(const Encounter& encounter, std::optional<BiomeKind> scenery, QWidget* parent)
    : QWidget(parent), encounter(encounter), scenery(scenery)
{
    setMinimumSize(680, 380);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    for (const Character* c : encounter.GetTurnOrder())
        shownHealth[c] = c->GetHealth();

    animation.setStartValue(0.0);
    animation.setEndValue(1.0);
    connect(&animation, &QVariantAnimation::valueChanged, this, [this]() { update(); });
    connect(&animation, &QVariantAnimation::finished, this, [this]()
    {
        Finish();
        emit Played();
    });
}

void BattleView::SetTarget(const Character* newTarget)
{
    target = newTarget;
    update();
}

void BattleView::SetBanner(const QString& text)
{
    banner = text;
    update();
}

void BattleView::Play(const FightEvent& newEvent)
{
    event = newEvent;
    hasEvent = true;
    animation.setDuration(event.check.roll > 0 ? 1500 : 900);
    animation.start();
}

void BattleView::ShowNow(const FightEvent& newEvent)
{
    event = newEvent;
    hasEvent = true;
    Finish();
}

void BattleView::Finish()
{
    if (event.target != nullptr)
        shownHealth[event.target] = event.healthAfter;
    update();
}

// ---- The scenery ----

// A line of hills from left to right
static QPainterPath Hills(QSize size, double base, double height, double waves, double shift)
{
    QPainterPath path(QPointF(0, size.height()));
    for (int x = 0; x <= size.width(); x += 6)
    {
        const double t = x / static_cast<double>(size.width()) * waves * 2 * M_PI + shift;
        path.lineTo(x, size.height() * (base - height * (0.5 + 0.3 * std::sin(t) + 0.2 * std::sin(2.3 * t + 1))));
    }
    path.lineTo(size.width() + 6, size.height());
    path.closeSubpath();
    return path;
}

static void DrawTrees(QPainter& p, QSize size, const QColor& color, bool pointed, QRandomGenerator& random)
{
    p.setBrush(color);
    for (int x = -20; x < size.width() + 20; x += random.bounded(34, 70))
    {
        const double foot = size.height() * 0.56 + random.bounded(10);
        const double height = size.height() * (0.2 + random.bounded(16) / 100.0);
        p.drawRect(QRectF(x - 3, foot - height * 0.4, 6, height * 0.4));
        if (pointed)
        {
            for (int i = 0; i < 3; i++)
            {
                const double top = foot - height + i * height * 0.22;
                const double half = height * (0.14 + 0.06 * i);
                p.drawPolygon(QPolygonF({{x - half, top + height * 0.36}, {x * 1.0, top}, {x + half, top + height * 0.36}}));
            }
        }
        else
        {
            p.drawEllipse(QPointF(x, foot - height * 0.66), height * 0.26, height * 0.3);
            p.drawEllipse(QPointF(x - height * 0.16, foot - height * 0.5), height * 0.2, height * 0.18);
            p.drawEllipse(QPointF(x + height * 0.16, foot - height * 0.5), height * 0.2, height * 0.18);
        }
    }
}

static void DrawHall(QPainter& p, QSize size, QRandomGenerator& random)
{
    p.fillRect(QRect(QPoint(0, 0), size), QColor("#2b2522"));
    const double floor = size.height() * 0.5;
    p.setPen(QPen(QColor("#1c1715"), 2));
    for (int row = 0; row * 26 < floor; row++)
    {
        for (int x = row % 2 == 0 ? 0 : -30; x < size.width(); x += 60)
        {
            p.setBrush(QColor("#51463e").darker(105 + random.bounded(25)));
            p.drawRect(QRectF(x, floor - (row + 1) * 26, 60, 26));
        }
    }
    p.setPen(Qt::NoPen);
    QLinearGradient ground(0, floor, 0, size.height());
    ground.setColorAt(0, QColor("#3a312b"));
    ground.setColorAt(1, QColor("#6a5a4b"));
    p.fillRect(QRectF(0, floor, size.width(), size.height() - floor), ground);

    for (const double x : {0.16, 0.5, 0.84})   // torches
    {
        const QPointF flame(size.width() * x, size.height() * 0.27);
        QRadialGradient light(flame, size.height() * 0.42);
        light.setColorAt(0, QColor(255, 190, 90, 170));
        light.setColorAt(1, QColor(255, 150, 60, 0));
        p.fillRect(QRect(QPoint(0, 0), size), light);
        p.setBrush(QColor("#3a2314"));
        p.drawRect(QRectF(flame.x() - 3, flame.y() + 6, 6, 34));
        p.setBrush(QColor("#f08a2c"));
        p.drawEllipse(flame, 8, 14);
        p.setBrush(QColor("#ffe08a"));
        p.drawEllipse(flame + QPointF(0, 4), 4, 8);
    }
}

static void DrawLandscape(QPainter& p, QSize size, BiomeKind kind, QRandomGenerator& random)
{
    const QColor color = BiomeColor(kind);
    QLinearGradient sky(0, 0, 0, size.height() * 0.6);
    const bool hot = kind == BiomeKind::VOLCANIC;
    sky.setColorAt(0, QColor(hot ? "#3a1a1c" : "#3d4f6e"));
    sky.setColorAt(1, QColor(hot ? "#d0662e" : "#f0b277"));
    p.fillRect(QRect(QPoint(0, 0), size), sky);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 236, 180, 220));
    p.drawEllipse(QPointF(size.width() * 0.72, size.height() * 0.3), 26, 26);

    const bool high = kind == BiomeKind::MOUNTAINS || kind == BiomeKind::SNOW || hot;
    p.setBrush(QColor("#5f6377"));
    if (high)
    {
        for (int x = -40; x < size.width(); x += 150)
        {
            const double top = size.height() * (0.16 + random.bounded(14) / 100.0);
            const double foot = size.height() * 0.6;
            p.setBrush(hot ? QColor("#4a2c2c") : QColor("#5f6377"));
            p.drawPolygon(QPolygonF({{x - 40.0, foot}, {x + 100.0, top}, {x + 240.0, foot}}));
            p.setBrush(hot ? QColor("#f08a2c") : QColor("#eef3f7"));
            p.drawPolygon(QPolygonF({{x + 72.0, top + (foot - top) * 0.2}, {x + 100.0, top}, {x + 128.0, top + (foot - top) * 0.2},
                                     {x + 108.0, top + (foot - top) * 0.15}, {x + 92.0, top + (foot - top) * 0.24}}));
        }
    }
    else
        p.drawPath(Hills(size, 0.56, 0.14, 1.4, 0.7));
    p.setBrush(color.darker(165));
    p.drawPath(Hills(size, 0.58, 0.08, 2.1, 2.2));

    if (kind == BiomeKind::FOREST)
        DrawTrees(p, size, color.darker(230), true, random);
    else if (kind == BiomeKind::JUNGLE || kind == BiomeKind::SWAMP)
        DrawTrees(p, size, color.darker(220), false, random);
    else if (kind == BiomeKind::COAST)
        p.fillRect(QRectF(0, size.height() * 0.46, size.width(), size.height() * 0.1), QColor("#3f7f9c"));

    QLinearGradient ground(0, size.height() * 0.5, 0, size.height());
    const QColor soil = kind == BiomeKind::COAST ? QColor("#dcc48a") : color;
    ground.setColorAt(0, soil.darker(150));
    ground.setColorAt(1, soil.darker(105));
    p.fillRect(QRectF(0, size.height() * 0.54, size.width(), size.height()), ground);
    for (int i = 0; i < 70; i++)   // stones and grass
    {
        const double y = size.height() * (0.57 + random.bounded(42) / 100.0);
        p.setBrush(soil.darker(135 + random.bounded(35)));
        p.drawEllipse(QPointF(random.bounded(size.width()), y), 2 + random.bounded(7), 1.5);
    }
}

// ---- Drawing the fight ----

std::vector<BattleView::Spot> BattleView::GetSpots() const
{
    std::vector<const Character*> sides[2];
    for (const Character* c : encounter.GetTurnOrder())
        sides[c->EarnsXp() ? 0 : 1].push_back(c);

    std::vector<Spot> spots;
    const double top = ORDER_HEIGHT + 8;
    const double room = height() - top - 6;
    for (int side = 0; side < 2; side++)
    {
        const int count = static_cast<int>(sides[side].size());
        const int columns = count <= 2 ? 1 : count <= 6 ? 2 : (count + 3) / 4;
        const int rows = (count + columns - 1) / columns;
        const double half = width() * 0.36;   // the die needs the middle
        const double radius = std::min({62.0, (room / rows - 44) / 2, half / columns / 2 - 8});
        for (int i = 0; i < count; i++)
        {
            const int column = i % columns;
            // The columns are shifted a bit, so it looks less like a table
            const double x = 12 + half * (columns == 1 ? 0.6 : (columns - 1 - column + 0.5) / columns);
            double y = top + room * (i / columns + 0.5) / rows - 18;
            if (rows > 1 || columns > 1)
                y += (column % 2 == 0 ? 7 : -7);
            spots.push_back({sides[side][i], {side == 0 ? x : width() - x, y}, std::max(14.0, radius)});
        }
    }
    return spots;
}

// Light text with a dark edge, so it can be read on every background
static void DrawText(QPainter& p, QPointF middle, const QString& text, int pixels, const QColor& color, bool bold = true)
{
    QFont font = p.font();
    font.setPixelSize(pixels);
    font.setBold(bold);
    const QFontMetricsF metrics(font);
    QPainterPath path;
    path.addText(middle.x() - metrics.horizontalAdvance(text) / 2, middle.y() + metrics.ascent() / 2 - 1, font, text);
    p.strokePath(path, QPen(QColor(30, 16, 8, 220), pixels / 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.fillPath(path, color);
}

void BattleView::DrawTurnOrder(QPainter& p) const
{
    p.fillRect(QRect(0, 0, width(), ORDER_HEIGHT), QColor(30, 16, 8, 190));
    p.setPen(QColor("#f3dfb5"));
    p.drawText(QRect(12, 0, 100, ORDER_HEIGHT), Qt::AlignVCenter, "Round " + QString::number(encounter.GetRound()));
    double x = 118;
    const double step = std::min(52.0, (width() - 130.0) / encounter.GetTurnOrder().size());
    for (const Character* c : encounter.GetTurnOrder())
    {
        const bool isCurrent = !encounter.IsFinished() && c == &encounter.CurrentActor();
        const int size = isCurrent ? 48 : 38;
        p.setOpacity(shownHealth.at(c) > 0 ? 1 : 0.3);
        p.drawPixmap(QPointF(x + (44 - size) / 2.0, (ORDER_HEIGHT - size) / 2.0), PortraitFor(*c, size));
        p.setOpacity(1);
        if (isCurrent)
        {
            p.setPen(QPen(QColor("#ffe08a"), 3));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(x + 22, ORDER_HEIGHT / 2.0), 25, 25);
        }
        x += step;
    }
}

void BattleView::DrawFighter(QPainter& p, const Spot& spot) const
{
    const Character& c = *spot.fighter;
    const int health = shownHealth.at(&c);
    const bool isUp = health > 0;
    const double r = spot.radius;
    QPointF middle = spot.middle;

    const double progress = hasEvent && animation.state() == QAbstractAnimation::Running ? animation.currentValue().toDouble() : 1;
    const double after = std::clamp((progress - LANDS) / 0.3, 0.0, 1.0);   // 0..1 while the blow lands
    if (event.actor == &c && event.target != nullptr && event.target != &c && progress < 1)
        middle.rx() += std::sin(after * M_PI) * (c.EarnsXp() ? 34 : -34);   // steps forward
    const bool isHit = event.target == &c && event.damage > 0 && progress < 1 && after > 0;
    if (isHit)
        middle.rx() += std::sin(after * 5 * M_PI) * 7 * (1 - after);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 90));
    p.drawEllipse(middle + QPointF(0, r * 0.98), r * 0.85, r * 0.2);

    if (isUp && !encounter.IsFinished() && &encounter.CurrentActor() == &c)
    {
        QRadialGradient glow(middle, r * 1.35);
        glow.setColorAt(0.6, QColor(255, 224, 138, 230));
        glow.setColorAt(1, QColor(255, 224, 138, 0));
        p.setBrush(glow);
        p.drawEllipse(middle, r * 1.35, r * 1.35);
    }
    p.setOpacity(isUp ? 1 : 0.4);
    const int size = qRound(2 * r);
    p.drawPixmap(middle - QPointF(r, r), PortraitFor(c, size));
    p.setOpacity(1);
    if (isHit)
    {
        p.setBrush(QColor(200, 30, 20, qRound(150 * (1 - after))));
        p.setPen(Qt::NoPen);
        p.drawEllipse(middle, r * 0.96, r * 0.96);
    }
    if (target == &c && isUp)
    {
        p.setPen(QPen(QColor("#ff5a3c"), 4, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(middle, r + 5, r + 5);
    }

    // Name, health and what is going on
    const QPointF below = spot.middle + QPointF(0, r);
    DrawText(p, below + QPointF(0, 9), ToQt(c.GetInfo().name), 14, QColor("#fff6dc"));
    const QRectF bar(below.x() - 46, below.y() + 19, 92, 11);
    p.setPen(QPen(QColor("#2a180d"), 1.5));
    p.setBrush(QColor("#2a180d"));
    p.drawRoundedRect(bar, 4, 4);
    const double part = c.GetMaxHealth() > 0 ? health / static_cast<double>(c.GetMaxHealth()) : 0;
    p.setBrush(part > 0.5 ? QColor("#5d9440") : part > 0.25 ? QColor("#d99a2b") : QColor("#b8382a"));
    if (part > 0)
        p.drawRoundedRect(QRectF(bar.left(), bar.top(), bar.width() * part, bar.height()), 4, 4);

    QString state;
    if (isUp)
    {
        DrawText(p, bar.center(), QString::number(health) + "/" + QString::number(c.GetMaxHealth()), 11, QColor("#ffffff"));
        QStringList names;
        for (const Condition condition : encounter.GetConditions(c))
            names.append(ToQt(ToString(condition)));
        state = names.join(", ");
    }
    else if (!c.EarnsXp())
        state = "Defeated";
    else if (encounter.IsOut(c))
        state = "Out of the fight";
    else
        state = "Down: " + QString::number(encounter.GetDeathSaves(c, true)) + " saved, "
                + QString::number(encounter.GetDeathSaves(c, false)) + " failed";
    if (!state.isEmpty())
        DrawText(p, middle + QPointF(0, -r - 7), state, 12, QColor("#ffe08a"));
}

void BattleView::DrawEvent(QPainter& p, const std::vector<Spot>& spots) const
{
    const bool isRunning = animation.state() == QAbstractAnimation::Running;
    const double progress = isRunning ? animation.currentValue().toDouble() : 1;
    const bool hasDie = event.check.roll > 0;
    const QPointF middle(width() / 2.0, ORDER_HEIGHT + (height() - ORDER_HEIGHT) * 0.42);

    if (hasDie)
    {
        DrawRollingDie(p, middle, 50, event.check, std::min(1.0, progress / LANDS));
        if (progress >= LANDS)
        {
            DrawText(p, middle + QPointF(0, 68), ToQt(ToString(event.check)) + " against " + QString::number(event.check.needed),
                     16, QColor("#fff6dc"));
            const bool isSave = event.actor != nullptr && event.target != nullptr && event.text.find(" uses ") != std::string::npos;
            const bool isDeathSave = event.target == nullptr || event.target == event.actor;
            const QString word = event.critical ? "Critical hit!" : isSave ? (event.check.success ? "Resisted" : "Not resisted")
                                 : isDeathSave ? (event.check.success ? "Success" : "Failure")
                                               : (event.check.success ? "Hit!" : "Miss");
            DrawText(p, middle + QPointF(0, 92), word, 22, event.critical ? QColor("#ffe08a") : QColor("#ffffff"));
        }
    }

    // The damage or healing floats up from the target
    if (isRunning && progress > LANDS && event.damage + event.healing > 0)
    {
        for (const Spot& spot : spots)
        {
            if (spot.fighter != event.target)
                continue;
            const double t = (progress - LANDS) / (1 - LANDS);
            p.setOpacity(1 - t * t * 0.8);
            DrawText(p, spot.middle - QPointF(0, spot.radius * (0.2 + 0.9 * t)),
                     event.damage > 0 ? "-" + QString::number(event.damage) : "+" + QString::number(event.healing),
                     event.critical ? 46 : 36, event.damage > 0 ? QColor("#ff6a4a") : QColor("#9be07a"));
            p.setOpacity(1);
        }
    }
}

void BattleView::paintEvent(QPaintEvent*)
{
    const QSize pixels = size() * devicePixelRatioF();
    if (background.size() != pixels)
    {
        background = QPixmap(pixels);
        background.setDevicePixelRatio(devicePixelRatioF());
        QPainter scenes(&background);
        scenes.setRenderHint(QPainter::Antialiasing);
        QRandomGenerator random(5);   // the same landscape every time
        if (!scenery || *scenery == BiomeKind::CAVES)
            DrawHall(scenes, size(), random);
        else
            DrawLandscape(scenes, size(), *scenery, random);
    }

    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.drawPixmap(0, 0, background);
    DrawTurnOrder(p);

    const std::vector<Spot> spots = GetSpots();
    for (const Spot& spot : spots)
        DrawFighter(p, spot);
    if (!banner.isEmpty())
        DrawText(p, QPointF(width() / 2.0, height() * 0.45), banner, 54, QColor("#ffe08a"));
    else if (hasEvent)
        DrawEvent(p, spots);
}

void BattleView::mousePressEvent(QMouseEvent* mouse)
{
    for (const Spot& spot : GetSpots())
    {
        const QPointF distance = mouse->position() - spot.middle;
        if (std::hypot(distance.x(), distance.y()) <= spot.radius + 6)
            emit FighterClicked(spot.fighter);
    }
}

} // namespace cforge
