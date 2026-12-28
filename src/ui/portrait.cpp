#include "ui/portrait.h"

#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>
#include <functional>

#include "character/character.h"
#include "ui/icons.h"
#include "ui/uihelpers.h"

namespace cforge
{

// Everything is drawn on a square of 100 x 100, with the face in the middle

namespace
{
const QColor INK(48, 28, 16);

struct Look
{
    CharacterRace race;
    CharacterClass job;
    QColor skin;
    QColor hair;
    QColor cloth;
    int hairStyle;   // 0 short, 1 long, 2 bald, 3 wild
    bool beard;
};

QColor Pick(uint seed, const QList<QColor>& colors)
{
    return colors[seed % colors.size()];
}

QColor ClassColor(CharacterClass c)
{
    switch (c)
    {
    case CharacterClass::BARBARIAN: return QColor("#8a5a34");
    case CharacterClass::BARD: return QColor("#a13d6b");
    case CharacterClass::CLERIC: return QColor("#e6dcc0");
    case CharacterClass::DRUID: return QColor("#5d7a3a");
    case CharacterClass::FIGHTER: return QColor("#8b939c");
    case CharacterClass::MONK: return QColor("#d0872e");
    case CharacterClass::PALADIN: return QColor("#c9ced6");
    case CharacterClass::RANGER: return QColor("#3f6b45");
    case CharacterClass::ROGUE: return QColor("#3d3a48");
    case CharacterClass::SORCERER: return QColor("#a83232");
    case CharacterClass::WARLOCK: return QColor("#54357a");
    case CharacterClass::WIZARD: return QColor("#2f5596");
    case CharacterClass::UNSET: break;
    }
    return QColor("#7a5a3a");
}

Look LookOf(const Character& c)
{
    // The same name always gives the same face. Not std::hash, that one can change per compiler.
    uint seed = 7;
    for (const char letter : c.GetInfo().name)
        seed = seed * 31 + static_cast<unsigned char>(letter);

    Look look;
    look.race = c.GetRace();
    look.job = c.GetCharacterClass();
    look.cloth = ClassColor(look.job);
    look.skin = Pick(seed / 3, {"#f3cfae", "#e6b48c", "#c98f63", "#9a6540", "#6d452b"});
    look.hair = Pick(seed / 7, {"#2b1d16", "#5a3520", "#8d5524", "#c98a3a", "#e2c27a", "#9b3a1d", "#8c8c8c"});
    look.hairStyle = seed / 11 % 4;
    look.beard = seed / 13 % 3 == 0;
    if (c.GetInfo().age >= 60)
        look.hair = QColor("#d9d9d6");

    switch (look.race)
    {
    case CharacterRace::DRAGONBORN: look.skin = Pick(seed, {"#b5472f", "#3f7f6b", "#c49a3a", "#4a6fa5"}); break;
    case CharacterRace::HALF_ORC: look.skin = Pick(seed, {"#7f9a5b", "#6b8a58", "#93a06a"}); break;
    case CharacterRace::TIEFLING: look.skin = Pick(seed, {"#b0494a", "#8a4a7c", "#c26a5a"}); break;
    case CharacterRace::ELF: look.hair = Pick(seed / 7, {"#f0e2b0", "#d8d8e0", "#3a2a22", "#a8552a"}); break;
    default: break;
    }
    if (look.race == CharacterRace::DWARF)
        look.beard = true;
    if (look.race == CharacterRace::ELF || look.race == CharacterRace::DRAGONBORN || look.race == CharacterRace::HALFLING)
        look.beard = false;
    if ((look.race == CharacterRace::ELF || look.race == CharacterRace::DWARF) && look.hairStyle == 2)
        look.hairStyle = 1;
    return look;
}

// Shapes are drawn on the left and mirrored to the right
void Both(QPainter& p, const std::function<void()>& draw)
{
    draw();
    p.save();
    p.translate(100, 0);
    p.scale(-1, 1);
    draw();
    p.restore();
}

QPainterPath Shape(const QString& points)
{
    // "x,y x,y ..." is a smooth closed line through the points
    QList<QPointF> list;
    for (const QString& pair : points.split(' '))
        list.append({pair.section(',', 0, 0).toDouble(), pair.section(',', 1).toDouble()});
    QPainterPath path((list.last() + list.first()) / 2);
    for (int i = 0; i < list.size(); i++)
        path.quadTo(list[i], (list[i] + list[(i + 1) % list.size()]) / 2);
    return path;
}

void DrawBody(QPainter& p, const Look& look)
{
    const bool armored = look.job == CharacterClass::FIGHTER || look.job == CharacterClass::PALADIN;
    const bool bare = look.job == CharacterClass::BARBARIAN || look.job == CharacterClass::MONK;
    p.setBrush(bare ? look.skin.darker(108) : look.cloth);
    p.drawPath(Shape("4,108 8,82 30,74 50,76 70,74 92,82 96,108 50,112"));
    p.setBrush(look.skin.darker(115));
    p.drawPath(Shape("41,60 59,60 60,80 50,84 40,80"));   // neck

    if (armored)
    {
        Both(p, [&]()
        {
            p.setBrush(look.cloth.lighter(112));
            p.drawPath(Shape("2,100 6,76 26,72 34,86 26,100"));
            p.setBrush(look.cloth.darker(115));
            p.drawPath(Shape("4,104 8,88 28,84 30,100"));
        });
        p.setBrush(look.job == CharacterClass::PALADIN ? QColor("#d9a441") : QColor("#7d2e26"));
        p.drawPath(Shape("36,80 50,88 64,80 62,88 50,96 38,88"));
    }
    else if (bare)
    {
        p.setBrush(look.cloth);   // a fur or a sash over one shoulder
        p.drawPath(Shape(look.job == CharacterClass::MONK ? "14,76 30,74 72,104 48,108" : "4,82 24,70 38,80 30,94 2,102"));
        if (look.job == CharacterClass::BARBARIAN)
            p.drawPath(Shape("96,82 76,70 62,80 70,94 98,102"));
    }
    else
    {
        Both(p, [&]()
        {
            p.setBrush(look.cloth.darker(125));   // the collar
            p.drawPath(Shape("34,74 42,78 50,96 44,98 28,82"));
        });
    }
}

void DrawEars(QPainter& p, const Look& look)
{
    p.setBrush(look.skin.darker(106));
    const bool isLong = look.race == CharacterRace::ELF;
    const bool isPointed = isLong || look.race == CharacterRace::HALF_ELF || look.race == CharacterRace::GNOME
                           || look.race == CharacterRace::HALFLING || look.race == CharacterRace::TIEFLING
                           || look.race == CharacterRace::HALF_ORC;
    Both(p, [&]()
    {
        if (isPointed)
            p.drawPath(Shape(isLong ? "31,54 26,52 12,32 20,38 31,42" : "31,55 25,52 18,40 25,42 31,44"));
        else
            p.drawEllipse(QPointF(28, 50), 4, 6);
    });
}

void DrawHead(QPainter& p, const Look& look)
{
    p.setBrush(look.skin);
    if (look.race == CharacterRace::DRAGONBORN)
    {
        p.drawPath(Shape("28,30 40,20 60,20 72,30 70,54 62,72 50,78 38,72 30,54"));
        p.setBrush(look.skin.lighter(112));
        p.drawPath(Shape("44,46 50,42 56,46 62,64 56,75 50,77 44,75 38,64"));   // the snout
        p.setBrush(look.skin.darker(125));
        for (const double y : {24.0, 31.0, 38.0})   // scales on the forehead
            p.drawPath(Shape(QString("46,%1 50,%2 54,%1 50,%3").arg(y).arg(y - 4).arg(y + 5)));
        p.setBrush(look.skin.darker(135));
        Both(p, [&]()
        {
            p.drawPath(Shape("32,30 28,14 38,8 42,22"));   // horns
            p.drawPath(Shape("29,42 18,40 27,50"));
            p.drawEllipse(QPointF(46.5, 62), 1.2, 0.8);
        });
        return;
    }
    const bool wide = look.race == CharacterRace::DWARF || look.race == CharacterRace::HALF_ORC;
    p.drawPath(Shape(wide ? "27,34 38,20 62,20 73,34 73,56 64,72 50,76 36,72 27,56"
                          : "29,34 39,21 61,21 71,34 70,55 60,72 50,77 40,72 30,55"));
}

void DrawFace(QPainter& p, const Look& look)
{
    const bool lizard = look.race == CharacterRace::DRAGONBORN;
    Both(p, [&]()
    {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(look.race == CharacterRace::TIEFLING || lizard ? "#f6d35b" : "#fbf6ea"));
        p.drawEllipse(QPointF(41, 46), 4.6, 3.2);
        p.setBrush(INK);
        p.drawEllipse(lizard ? QRectF(40.4, 43.4, 1.8, 5.4) : QRectF(39.4, 43.8, 4.2, 4.6));
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(42.4, 45), 0.8, 0.8);
        p.setPen(QPen(look.hairStyle == 2 || lizard ? INK : look.hair.darker(130), 2.2, Qt::SolidLine, Qt::RoundCap));
        const bool angry = look.race == CharacterRace::HALF_ORC || look.job == CharacterClass::BARBARIAN || lizard;
        p.drawLine(QPointF(35.5, angry ? 38 : 40), QPointF(45.5, angry ? 41.5 : 39.5));
    });
    if (lizard)
    {
        p.setPen(QPen(INK, 1.4, Qt::SolidLine, Qt::RoundCap));
        QPainterPath jaw(QPointF(39, 65));
        jaw.quadTo(QPointF(50, 74), QPointF(61, 65));
        p.setBrush(Qt::NoBrush);
        p.drawPath(jaw);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#fbf6ea"));
        Both(p, [&]() { p.drawPath(Shape("42,67 45,69 43,73")); });
        return;
    }
    QPainterPath nose(QPointF(50, 46));
    nose.quadTo(QPointF(55, 57), QPointF(49, 57));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(look.skin.darker(150), 1.6, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(nose);
    QPainterPath mouth(QPointF(43, 64));
    mouth.quadTo(QPointF(50, 68), QPointF(57, 63.5));
    p.setPen(QPen(QColor(110, 45, 35), 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(mouth);
}

void DrawBeard(QPainter& p, const Look& look)
{
    p.setBrush(look.hair);
    if (look.race == CharacterRace::DWARF)
        p.drawPath(Shape("27,50 34,60 50,58 66,60 73,50 74,74 62,94 50,102 38,94 26,74"));
    else
        p.drawPath(Shape("30,54 36,61 50,59 64,61 70,54 69,68 60,80 50,83 40,80 31,68"));
    p.setBrush(QColor(110, 45, 35));
    p.drawPath(Shape("43,64 50,66 57,64 54,68 46,68"));
}

void DrawHair(QPainter& p, const Look& look)
{
    p.setBrush(look.hair);
    switch (look.hairStyle)
    {
    case 0: p.drawPath(Shape("27,42 26,24 40,13 62,13 75,26 73,42 68,32 54,27 38,31 32,34")); break;
    case 1: p.drawPath(Shape("26,46 25,24 40,12 60,12 75,24 74,46 69,34 50,22 31,34")); break;
    case 3: p.drawPath(Shape("26,44 18,30 28,24 26,12 40,15 48,6 56,14 70,8 72,22 83,28 74,44 70,32 58,29 52,33 42,28 32,34")); break;
    default: break;   // bald
    }
}

// What is on the head, and what they carry over their shoulder
void DrawHat(QPainter& p, const Look& look)
{
    const QColor gold("#d9a441");
    switch (look.job)
    {
    case CharacterClass::WIZARD:
        p.setBrush(look.cloth);
        p.drawPath(Shape("28,30 40,4 56,-10 60,-6 58,8 72,30 50,24"));
        p.drawPath(Shape("12,32 34,22 66,22 88,32 66,34 34,34"));
        p.setBrush(gold);
        p.drawEllipse(QPointF(50, 16), 3.2, 3.2);
        break;
    case CharacterClass::ROGUE:
    case CharacterClass::RANGER:
    case CharacterClass::WARLOCK:
        p.setBrush(look.cloth.darker(108));   // a hood
        p.drawPath(Shape("20,84 18,40 30,10 50,2 70,10 82,40 80,84 68,74 72,42 60,22 50,18 40,22 28,42 32,74"));
        break;
    case CharacterClass::FIGHTER:
        p.setBrush(look.cloth.lighter(108));   // an open helmet
        p.drawPath(Shape("25,62 23,32 34,10 50,6 66,10 77,32 75,62 69,60 69,36 58,30 50,34 42,30 31,36 31,60"));
        p.setBrush(QColor("#a83232"));
        p.drawPath(Shape("46,8 44,-6 58,-8 72,2 58,4 54,10"));
        break;
    case CharacterClass::PALADIN:
        p.setBrush(gold);   // a circlet
        p.drawPath(Shape("27,34 38,27 50,25 62,27 73,34 62,32 50,31 38,32"));
        p.setBrush(QColor("#6fb3d9"));
        p.drawEllipse(QPointF(50, 28), 3, 3.4);
        break;
    case CharacterClass::CLERIC:
        p.setBrush(look.cloth);
        p.drawPath(Shape("26,40 24,20 36,6 50,3 64,6 76,20 74,40 64,26 50,22 36,26"));
        p.setBrush(gold);
        p.drawRect(QRectF(48.4, 8, 3.2, 11));
        p.drawRect(QRectF(45, 11, 10, 3.2));
        break;
    case CharacterClass::DRUID:
        for (const QPointF& leaf : {QPointF(30, 28), QPointF(38, 21), QPointF(50, 18), QPointF(62, 21), QPointF(70, 28)})
        {
            p.setBrush(QColor(leaf.x() == 50 ? "#8fb04a" : "#6d8f3c"));
            p.drawEllipse(leaf, 6, 3.6);
        }
        break;
    case CharacterClass::BARD:
        p.setBrush(look.cloth);   // a beret with a feather
        p.drawPath(Shape("24,30 22,16 44,4 72,8 80,24 70,28 48,24"));
        p.setBrush(QColor("#f3dfb5"));
        p.drawPath(Shape("66,12 78,-8 90,-4 80,10 70,16"));
        break;
    case CharacterClass::MONK:
        p.setBrush(look.cloth);
        p.drawPath(Shape("28,34 40,29 60,29 72,34 60,35 40,35"));
        break;
    case CharacterClass::BARBARIAN:
        p.setPen(QPen(QColor("#2f5596"), 3.4, Qt::SolidLine, Qt::RoundCap));   // war paint
        Both(p, [&]() { p.drawLine(QPointF(35, 53), QPointF(42, 56)); });
        break;
    case CharacterClass::SORCERER:
        p.setBrush(QColor("#f08a2c"));   // a small flame above the hand
        p.drawPath(Shape("78,94 76,82 84,70 86,78 92,82 90,94"));
        p.setBrush(QColor("#ffe08a"));
        p.drawPath(Shape("81,93 81,86 85,80 88,88 87,93"));
        break;
    case CharacterClass::UNSET:
        break;
    }
}

void DrawBehind(QPainter& p, const Look& look)
{
    auto stick = [&p](const QColor& color, double width, QPointF from, QPointF to)
    {
        p.setPen(QPen(INK, width + 2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(from, to);
        p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(from, to);
        p.setPen(QPen(INK, 1.2));
    };
    switch (look.job)
    {
    case CharacterClass::WIZARD:
    case CharacterClass::DRUID:
        stick("#7a4d28", 3.4, {88, 104}, {86, 28});
        p.setBrush(look.job == CharacterClass::WIZARD ? QColor("#7fd0ea") : QColor("#8fb04a"));
        p.drawEllipse(QPointF(86, 24), 6, 6);
        break;
    case CharacterClass::FIGHTER:
    case CharacterClass::PALADIN:
        stick("#d5dade", 4, {84, 74}, {93, 22});
        stick("#d9a441", 3, {76, 72}, {93, 76});
        break;
    case CharacterClass::BARBARIAN:
        stick("#7a4d28", 3.4, {82, 90}, {90, 22});
        p.setBrush(QColor("#b9c0c6"));
        p.drawPath(Shape("88,20 72,14 68,34 88,36"));
        break;
    case CharacterClass::RANGER:
        for (const double x : {76.0, 82.0, 88.0})
        {
            stick("#c98a3a", 1.6, {x - 4, 80}, {x, 24});
            p.setBrush(QColor("#a83232"));
            p.drawPath(Shape(QString("%1,30 %2,16 %3,30").arg(x - 3).arg(x).arg(x + 3)));
        }
        break;
    default:
        break;
    }

    if (look.hairStyle == 1 && look.race != CharacterRace::DRAGONBORN)
    {
        p.setBrush(look.hair.darker(112));   // long hair falls behind the shoulders
        p.drawPath(Shape("24,40 28,16 50,8 72,16 76,40 82,78 70,90 30,90 18,78"));
    }
}

void DrawPortrait(QPainter& p, const Look& look)
{
    QRadialGradient light(QPointF(50, 38), 70);
    light.setColorAt(0, look.cloth.lighter(150).toHsv().valueF() > 0.9 ? QColor("#8a6a44") : look.cloth.lighter(135));
    light.setColorAt(1, QColor("#2a180d"));
    p.fillRect(QRectF(0, 0, 100, 100), light);

    p.translate(4, 9);   // a bit smaller, so hats and staffs fit in the circle
    p.scale(0.92, 0.92);
    const QPen line(INK, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    const bool lizard = look.race == CharacterRace::DRAGONBORN;
    p.setPen(line);
    DrawBehind(p, look);
    p.setPen(line);
    DrawBody(p, look);
    if (!lizard)
        DrawEars(p, look);
    DrawHead(p, look);
    DrawFace(p, look);
    p.setPen(line);
    if (look.beard)
        DrawBeard(p, look);
    if (!lizard)
        DrawHair(p, look);
    if (look.race == CharacterRace::TIEFLING)
    {
        p.setBrush(QColor("#4a3038"));
        Both(p, [&]() { p.drawPath(Shape("34,28 24,18 24,2 30,12 42,22")); });
    }
    if (look.race == CharacterRace::HALF_ORC)
    {
        p.setBrush(QColor("#fbf6ea"));
        Both(p, [&]() { p.drawPath(Shape("41,66 42,57 46,66")); });
    }
    p.setPen(line);
    DrawHat(p, look);
}
}

QPixmap PortraitFor(const Character& c, int size)
{
    const CharacterInfo& info = c.GetInfo();
    const QString key = QString("portrait/%1/%2/%3/%4/%5/%6/%7").arg(ToQt(info.name), ToQt(info.icon)).arg(size)
                            .arg(static_cast<int>(c.GetRace())).arg(static_cast<int>(c.GetCharacterClass()))
                            .arg(info.age >= 60).arg(c.IsEnemy());
    QPixmap portrait;
    if (QPixmapCache::find(key, &portrait))
        return portrait;

    // Twice as big as asked, so it is sharp on a scaled Windows desktop too
    portrait = QPixmap(2 * size, 2 * size);
    portrait.fill(Qt::transparent);
    QPainter p(&portrait);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.scale(size / 50.0, size / 50.0);
    QPainterPath circle;
    circle.addEllipse(QPointF(50, 50), 48, 48);
    p.save();
    p.setClipPath(circle);
    if (c.IsEnemy() || !info.icon.empty())
        p.drawPixmap(QRectF(1, 1, 98, 98), IconFor(c).pixmap(256, 256), QRectF());
    else
        DrawPortrait(p, LookOf(c));
    p.restore();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(c.IsEnemy() ? QColor("#a02a1c") : QColor("#d9a441"), 4));
    p.drawEllipse(QPointF(50, 50), 47.5, 47.5);
    p.end();
    portrait.setDevicePixelRatio(2);
    QPixmapCache::insert(key, portrait);
    return portrait;
}

} // namespace cforge
