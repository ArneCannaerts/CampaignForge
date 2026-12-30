#include "ui/mapview.h"

#include <QApplication>
#include <QEventLoop>
#include <QImageReader>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QVariantAnimation>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <map>

#include "content/ambience.h"
#include "ui/dieview.h"
#include "ui/icons.h"
#include "ui/mapshapes.h"
#include "ui/panel.h"
#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/enemyspot.h"
#include "world/interior.h"
#include "world/map.h"
#include "world/worldclock.h"

namespace cforge
{

static const QColor INK(62, 36, 18);
static const QColor SELECTED(170, 30, 20);

QColor BiomeColor(BiomeKind kind)
{
    switch (kind)
    {
    case BiomeKind::FOREST: return QColor(104, 142, 74);
    case BiomeKind::MOUNTAINS: return QColor(150, 140, 130);
    case BiomeKind::CAVES: return QColor(112, 98, 104);
    case BiomeKind::JUNGLE: return QColor(52, 122, 70);
    case BiomeKind::DESERT: return QColor(236, 190, 92);
    case BiomeKind::SNOW: return QColor(206, 226, 238);
    case BiomeKind::PLAINS: return QColor(184, 196, 98);
    case BiomeKind::SWAMP: return QColor(110, 122, 72);
    case BiomeKind::COAST: return QColor(98, 162, 190);
    case BiomeKind::VOLCANIC: return QColor(190, 84, 58);
    }
    return INK;
}

MapView::MapView(Mode mode, QWidget* parent)
    : QWidget(parent), mode(mode), parchment(":/map.png")
{
    setMinimumSize(420, 240);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    if (mode != Mode::LOOK)
        setCursor(Qt::CrossCursor);
    else
    {
        alive.start();
        connect(&heartbeat, &QTimer::timeout, this, [this]()
        {
            if (isVisible() && !Panel::IsAnyOpen())
                update();
        });
        heartbeat.start(50);
    }
}

void MapView::Changed()
{
    still = QPixmap();
    update();
}

void MapView::resizeEvent(QResizeEvent*)
{
    zoom = 1;
    view = QPointF();
    Changed();
}

void MapView::SetHours(double newHours)
{
    hours = newHours;
    update();
}

void MapView::SetTravellers(const std::vector<Traveller>& newTravellers)
{
    travellers = newTravellers;
    update();
}

void MapView::SetStreetTalk(const QStringList& lines)
{
    streetTalk = lines;
}

static double LengthOf(const QPolygonF& line)
{
    double length = 0;
    for (int i = 1; i < line.size(); i++)
        length += QLineF(line[i - 1], line[i]).length();
    return length;
}

// The spot after walking this part (0 to 1) of a line
static QPointF SpotOn(const QPolygonF& line, double part)
{
    double left = part * LengthOf(line);
    for (int i = 1; i < line.size(); i++)
    {
        const double length = QLineF(line[i - 1], line[i]).length();
        if (length > 0 && left <= length)
            return line[i - 1] + (line[i] - line[i - 1]) * (left / length);
        left -= length;
    }
    return line.last();
}

void MapView::Walk(const std::vector<Coordinate>& points, double fromHours, double toHours)
{
    QPolygonF line;
    for (const Coordinate c : points)
        line.append(QPointF(c.x, c.y));
    const double distance = LengthOf(line);
    if (Speed::IsFast() || distance < 1)
        return;

    zoom = 1;   // so the whole journey can be seen
    view = QPointF();
    Changed();

    // Nothing else can be clicked until they arrive
    QWidget blocker(window(), Qt::SubWindow);
    blocker.setGeometry(window()->rect());
    blocker.setFocusPolicy(Qt::StrongFocus);
    blocker.show();
    blocker.raise();
    QPointer<QWidget> focusBefore = window()->focusWidget();
    blocker.setFocus();

    QVariantAnimation animation;
    animation.setDuration(static_cast<int>(std::clamp(distance * 7, 700.0, 3500.0)));
    animation.setStartValue(0.0);
    animation.setEndValue(1.0);
    QEventLoop loop;
    connect(&animation, &QVariantAnimation::valueChanged, this, [&](const QVariant& value)
    {
        const double part = value.toDouble();
        walking = SpotOn(line, part);
        SetHours(fromHours + (toHours - fromHours) * part);
    });
    connect(&animation, &QVariantAnimation::finished, &loop, &QEventLoop::quit);
    animation.start();
    loop.exec();
    animation.stop();
    walking.reset();
    if (focusBefore)
        focusBefore->setFocus();
}

void MapView::SetFilling(bool f)
{
    filling = f;
    setCursor(f ? Qt::PointingHandCursor : Qt::CrossCursor);
}

void MapView::SetMap(const Map* newMap)
{
    map = newMap;
    OpenPlace(nullptr);
}

void MapView::OpenPlace(const POI* place)
{
    if (place != openPlace)
    {
        zoom = 1;
        view = QPointF();
    }
    openPlace = place;
    selected = -1;
    Changed();
}

void MapView::LoadMapImage()
{
    std::string image;
    if (map != nullptr)
        image = openPlace != nullptr ? openPlace->GetMapImage() : map->GetMapImage();
    if (image == mapImage)
        return;

    mapImage = image;
    scaledParchment = QPixmap();
    QImageReader reader(PicturePath(image));
    reader.setAutoTransform(true);   // a photo can be stored on its side
    parchment = image.empty() ? QPixmap() : QPixmap::fromImage(reader.read());
    if (parchment.isNull())
    {
        parchment = QPixmap(":/map.png");   // also when the uploaded file is gone
        hasPicture = false;
    }
    else
        hasPicture = true;
}

void MapView::SetParty(std::optional<Coordinate> position)
{
    party = position;
    update();
}

void MapView::SetSpot(std::optional<Coordinate> position)
{
    spot = position;
    update();
}

double MapView::PinSize() const
{
    if (openPlace != nullptr)
        return 30;   // the buildings of a town are bigger than the town on the world map
    return std::min(12 + 4 * zoom, 26.0);
}

void MapView::SetSelected(int row)
{
    selected = row;
    Changed();
}

// ---- From map to screen and back ----

QRectF MapView::Frame() const
{
    // The picture keeps its own shape, the coordinates are spread over it
    const QSizeF size = QSizeF(parchment.size()).scaled(QSizeF(this->size()), Qt::KeepAspectRatio);
    return QRectF((width() - size.width()) / 2, (height() - size.height()) / 2, size.width(), size.height());
}

QRectF MapView::MapRect() const
{
    const QRectF frame = Frame();
    return QRectF(frame.topLeft() - view, frame.size() * zoom);
}

void MapView::MoveView(QPointF distance)
{
    const QSizeF room = MapRect().size() - Frame().size();
    view = QPointF(std::clamp(view.x() + distance.x(), 0.0, std::max(0.0, room.width())),
                   std::clamp(view.y() + distance.y(), 0.0, std::max(0.0, room.height())));
    Changed();
}

void MapView::ZoomTo(double newZoom, QPointF fixed)
{
    newZoom = std::clamp(newZoom, 1.0, 5.0);
    const QPointF spotOnMap = (fixed - MapRect().topLeft()) / zoom;
    zoom = newZoom;
    view = QPointF();
    MoveView(spotOnMap * zoom - (fixed - Frame().topLeft()));
}

void MapView::wheelEvent(QWheelEvent* event)
{
    ZoomTo(zoom * std::pow(1.2, event->angleDelta().y() / 120.0), event->position());
    event->accept();
}

QPointF MapView::ToScreen(Coordinate c) const
{
    const QRectF rect = MapRect();   // y goes up on the map and down on the screen
    return QPointF(rect.left() + rect.width() * c.x / MAP_WIDTH, rect.bottom() - rect.height() * c.y / MAP_HEIGHT);
}

Coordinate MapView::ToMap(QPointF point) const
{
    const QRectF rect = MapRect();
    const int x = qRound((point.x() - rect.left()) * MAP_WIDTH / rect.width());
    const int y = qRound((rect.bottom() - point.y()) * MAP_HEIGHT / rect.height());
    return {std::clamp(x, 0, MAP_WIDTH), std::clamp(y, 0, MAP_HEIGHT)};
}

int MapView::PlaceAt(QPointF point) const
{
    // From last to first, because the last one is drawn on top
    for (int i = static_cast<int>(map->GetPois().size()) - 1; i >= 0; i--)
    {
        if (map->GetPois()[i]->GetParent() != openPlace || (mode == Mode::LOOK && map->GetPois()[i]->IsHidden()))
            continue;   // it lies on another map, or the players don't know it yet
        const QPointF distance = ToScreen(map->GetPois()[i]->GetCoordinates()) - point;
        if (std::hypot(distance.x(), distance.y()) <= PinSize() + 3)
            return i;
    }
    return -1;
}

// ---- Drawing ----

// Text in ink, with a light edge so it can be read on every biome
static void DrawInkText(QPainter& painter, QPointF middle, const QString& text, const QFont& font)
{
    const QFontMetricsF metrics(font);
    QPainterPath path;
    path.addText(middle.x() - metrics.horizontalAdvance(text) / 2, middle.y() + metrics.ascent() / 2 - 1, font, text);
    painter.strokePath(path, QPen(QColor(250, 232, 196, 210), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.fillPath(path, INK);
}

void MapView::DrawStill(QPainter& painter)
{
    const QRect rect = Frame().toRect();
    const QSize pixels = rect.size() * devicePixelRatioF();   // sharp on a scaled Windows desktop too
    if (scaledParchment.size() != pixels)
        scaledParchment = parchment.scaled(pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (zoom == 1)
        painter.drawPixmap(rect, scaledParchment);
    else
    {
        const double scale = parchment.width() / MapRect().width();   // only the part that you see
        painter.drawPixmap(QRectF(rect), parchment, QRectF(view * scale, QSizeF(rect.size()) * scale));
    }
    if (map == nullptr)
        return;

    painter.setClipRect(rect);
    // A picture has to look the same in the game, so only the creator sees the biomes on it
    if (openPlace == nullptr && !(hasPicture && mode == Mode::LOOK))
    {
        DrawBiomes(painter);
        DrawRoads(painter);
    }
    DrawPlaces(painter);
    if (openPlace != nullptr)
        DrawInkText(painter, QPointF(rect.center().x(), rect.top() + 32), ToQt(openPlace->GetName()), TitleFont(17));
}

void MapView::paintEvent(QPaintEvent*)
{
    LoadMapImage();
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    if (mode != Mode::LOOK)
    {
        DrawStill(painter);
        if (map != nullptr && openPlace == nullptr)
            DrawParty(painter);
        painter.setPen(QPen(SELECTED, 2.5, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawPolyline(drawing);
        return;
    }

    if (still.isNull())
    {
        still = QPixmap(size() * devicePixelRatioF());
        still.setDevicePixelRatio(devicePixelRatioF());
        still.fill(Qt::transparent);
        QPainter stillPainter(&still);
        stillPainter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        DrawStill(stillPainter);
    }
    painter.drawPixmap(0, 0, still);
    if (map == nullptr)
        return;

    const double seconds = alive.elapsed() / 1000.0;
    painter.setClipRect(Frame());
    if (openPlace == nullptr)
        DrawTraffic(painter, seconds);
    else
        DrawPeople(painter, seconds);
    if (!hasPicture || !QString::fromStdString(mapImage).startsWith("uploads/"))   // an uploaded map keeps its own colors
        DrawSky(painter, seconds);
    if (openPlace == nullptr)
        DrawParty(painter);
    else
        DrawTravellersInside(painter);
}

// ---- What moves ----

// A number from 0 to 1 that looks random, but is always the same for the same 'number'
static double Chance(int number)
{
    const double value = std::sin(number * 127.1 + 11.7) * 43758.5453;
    return value - std::floor(value);
}

double MapView::Darkness() const
{
    const double hour = std::fmod(hours, 24);
    if (hour < 5 || hour > 22)
        return 1;
    if (hour < 7)
        return (7 - hour) / 2;
    return hour > 18 ? (hour - 18) / 4 : 0;
}

static void DrawCart(QPainter& painter, QPointF at, bool toRight, double seconds)
{
    painter.save();
    painter.translate(at + QPointF(0, std::sin(seconds * 9) * 0.6));
    painter.scale(toRight ? 1.15 : -1.15, 1.15);
    painter.setPen(QPen(INK, 1.4));
    painter.setBrush(QColor("#e9d8b0"));   // the cover
    painter.drawChord(QRectF(-10, -13, 14, 18), 0, 180 * 16);
    painter.setBrush(QColor("#7a4a26"));
    painter.drawRect(QRectF(-11, -4, 16, 4));
    painter.setBrush(QColor("#8a5a38"));   // the horse
    painter.drawEllipse(QRectF(8, -7, 9, 5));
    painter.drawEllipse(QRectF(15, -11, 4, 5));
    painter.drawLine(QPointF(10, -3), QPointF(10 + std::sin(seconds * 9) * 2, 2));
    painter.drawLine(QPointF(15, -3), QPointF(15 - std::sin(seconds * 9) * 2, 2));
    painter.setBrush(QColor("#c89a5c"));
    painter.drawEllipse(QPointF(-7, 0), 3, 3);
    painter.drawEllipse(QPointF(2, 0), 3, 3);
    painter.restore();
}

void MapView::DrawTraffic(QPainter& painter, double seconds) const
{
    std::vector<QPointF> towns;
    for (const std::unique_ptr<POI>& place : map->GetPois())
    {
        if (place->GetParent() != nullptr || place->IsHidden())
            continue;
        const QPointF middle = ToScreen(place->GetCoordinates());
        if (place->GetKind() == POIKind::CITY || place->GetKind() == POIKind::CASTLE)
        {
            towns.push_back(middle);
            painter.setPen(Qt::NoPen);
            for (int i = 0; i < 4; i++)   // smoke from the chimneys
            {
                const double age = std::fmod(seconds / 4 + i / 4.0, 1);
                painter.setBrush(QColor(90, 80, 75, static_cast<int>(95 * (1 - age))));
                painter.drawEllipse(middle + QPointF(7 + age * 14 + std::sin(age * 6) * 2, -16 - age * 30), 2.5 + age * 6, 2 + age * 5);
            }
        }
        else if (place->GetKind() == POIKind::ENEMIES && !static_cast<const EnemySpot&>(*place).IsCleared())
        {
            const double beat = std::fmod(seconds / 2, 1);   // a warning that spreads out
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(170, 30, 20, static_cast<int>(130 * (1 - beat))), 2));
            painter.drawEllipse(middle, PinSize() + beat * 12, PinSize() + beat * 12);
        }
    }

    // Carts on the roads, there and back again. A campaign without roads has them between its towns.
    const QRectF rect = MapRect();
    std::vector<QPolygonF> lines;
    for (const Road& road : map->GetRoads())
    {
        QPolygonF line;
        for (const Coordinate c : road.points)
            line.append(ToScreen(c));
        lines.push_back(line);
    }
    for (std::size_t i = 1; map->GetRoads().empty() && i < towns.size(); i++)
        lines.push_back(QPolygonF({towns[i - 1], towns[i]}));
    const int carts = Darkness() > 0.8 ? 0 : std::min<int>(4, static_cast<int>(lines.size()));   // they sleep at night
    for (int i = 0; i < carts; i++)
    {
        const double trip = std::fmod(seconds * 9 / std::max(1.0, LengthOf(lines[i])) + Chance(i), 2);
        const double part = trip < 1 ? trip : 2 - trip;
        const QPointF at = SpotOn(lines[i], part);
        const QPointF next = SpotOn(lines[i], std::min(1.0, part + 0.02));
        DrawCart(painter, at, (next.x() >= at.x()) == (trip < 1), seconds);
    }

    if (Darkness() < 0.6)   // a few birds
    {
        painter.setPen(QPen(INK, 1.6, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        for (int i = 0; i < 5; i++)
        {
            const double x = std::fmod(seconds * 26 + (i % 3) * 17, rect.width() + 300) - 60;
            const double y = rect.height() * (0.25 + 0.2 * Chance(static_cast<int>(seconds * 26 / (rect.width() + 300)))) + i * 11 + std::sin(seconds + i) * 4;
            const double wing = std::sin(seconds * 8 + i * 2) * 3;
            QPainterPath bird(rect.topLeft() + QPointF(x - 6, y - wing));
            bird.quadTo(rect.topLeft() + QPointF(x - 2, y - 3), rect.topLeft() + QPointF(x, y));
            bird.quadTo(rect.topLeft() + QPointF(x + 2, y - 3), rect.topLeft() + QPointF(x + 6, y - wing));
            painter.drawPath(bird);
        }
    }
}

void MapView::DrawPeople(QPainter& painter, double seconds) const
{
    int amount = 0;
    if (openPlace->GetKind() == POIKind::CITY)
        amount = 10;
    else if (openPlace->GetKind() == POIKind::CASTLE)
        amount = 6;
    else if (openPlace->GetKind() == POIKind::INTERIOR && static_cast<const Interior&>(*openPlace).GetType() == InteriorKind::INN)
        amount = 5;
    if (Darkness() > 0.8)
        amount /= 3;
    // A dead city has no villagers, and nobody takes a walk between monsters
    bool isInhabited = !openPlace->GetResidents().empty();
    for (const POI* place : map->GetPlacesInside(openPlace))
        isInhabited = isInhabited || !place->GetResidents().empty();
    if (!isInhabited || !openPlace->GetEnemies().empty())
        amount = 0;
    if (amount == 0)
        return;

    // They walk from door to door, with a stop somewhere in between
    std::vector<QPointF> doors;
    for (const POI* place : map->GetPlacesInside(openPlace))
        doors.push_back(ToScreen(place->GetCoordinates()) + QPointF(0, PinSize() + 22));
    const QRectF rect = MapRect();
    auto goal = [&](int person, int trip)
    {
        const int number = person * 57 + trip;
        if (!doors.empty() && trip % 2 == 0)
            return doors[static_cast<std::size_t>(Chance(number) * doors.size())] + QPointF(Chance(number + 9) * 30 - 15, Chance(number + 5) * 10);
        return QPointF(rect.left() + rect.width() * (0.1 + 0.8 * Chance(number)), rect.top() + rect.height() * (0.2 + 0.7 * Chance(number + 31)));
    };

    static const QColor CLOTHES[] = {QColor("#7a2f2f"), QColor("#2f5a7a"), QColor("#4f6b34"), QColor("#7a5a2f"), QColor("#5a3f7a")};
    const int speaker = static_cast<int>(seconds / 5) % amount;   // one of them says something
    for (int i = 0; i < amount; i++)
    {
        const double time = seconds / (9 + 5 * Chance(i)) + Chance(i + 77) * 20;
        const int trip = static_cast<int>(time);
        const double part = std::min(1.0, (time - trip) * 1.3);   // and a short rest at the end
        const QPointF from = goal(i, trip);
        const QPointF to = goal(i, trip + 1);
        const double step = part < 1 ? std::abs(std::sin(seconds * 7 + i)) * 2.5 : 0;
        const QPointF feet = from + (to - from) * part;

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(40, 20, 8, 70));
        painter.drawEllipse(feet, 7, 2.5);
        painter.setPen(QPen(INK, 1.4));
        painter.setBrush(CLOTHES[i % 5]);
        QPainterPath body(feet + QPointF(-6, -step));
        body.quadTo(feet + QPointF(-5, -15 - step), feet + QPointF(0, -16 - step));
        body.quadTo(feet + QPointF(5, -15 - step), feet + QPointF(6, -step));
        body.closeSubpath();
        painter.drawPath(body);
        painter.setBrush(QColor(i % 3 == 0 ? "#8a5a38" : "#e8bf95"));
        painter.drawEllipse(feet + QPointF(0, -19 - step), 4.5, 4.5);

        if (i == speaker && std::fmod(seconds, 5) < 3 && !streetTalk.isEmpty())
        {
            const QString text = streetTalk[static_cast<int>(seconds / 5) % streetTalk.size()];
            QRectF bubble = QFontMetricsF(painter.font()).boundingRect(text).adjusted(-9, -4, 9, 4);
            bubble.moveCenter(feet + QPointF(0, -46));
            bubble.moveLeft(std::clamp(bubble.left(), rect.left() + 6, rect.right() - bubble.width() - 6));
            painter.setBrush(QColor(255, 250, 236, 235));
            painter.drawRoundedRect(bubble, 8, 8);
            painter.drawText(bubble, Qt::AlignCenter, text);
        }
    }
}

void MapView::DrawWeather(QPainter& painter, const QPolygonF& area, Weather kind, double seconds) const
{
    if (kind != Weather::RAIN && kind != Weather::SNOW && kind != Weather::FOG)
        return;

    painter.save();
    QPainterPath clip;
    clip.addPolygon(area);
    painter.setClipPath(clip, Qt::IntersectClip);
    const QRectF box = area.boundingRect();
    const int amount = std::min(170, static_cast<int>(box.width() * box.height() / (kind == Weather::FOG ? 9000 : 750)));
    for (int i = 0; i < amount; i++)
    {
        const double x = Chance(i);
        const double y = Chance(i + 500);
        if (kind == Weather::RAIN)
        {
            const QPointF at(box.left() + box.width() * x, box.top() + std::fmod(box.height() * y + seconds * 330, box.height()));
            painter.setPen(QPen(QColor(60, 90, 130, 150), 1.3));
            painter.drawLine(at, at + QPointF(-3, 11));
        }
        else if (kind == Weather::SNOW)
        {
            const QPointF at(box.left() + box.width() * x + std::sin(seconds + i) * 6, box.top() + std::fmod(box.height() * y + seconds * 32, box.height()));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255, 255, 255, 220));
            painter.drawEllipse(at, 1.9, 1.9);
        }
        else
        {
            const QPointF at(box.left() - 60 + std::fmod(box.width() * x + seconds * 7, box.width() + 120), box.top() + box.height() * y);
            QRadialGradient mist(at, 75);
            mist.setColorAt(0, QColor(235, 235, 225, 95));
            mist.setColorAt(1, QColor(235, 235, 225, 0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(mist);
            painter.drawEllipse(at, 75, 45);
        }
    }
    painter.restore();
}

void MapView::DrawSky(QPainter& painter, double seconds) const
{
    const QRectF rect = Frame();
    const int now = static_cast<int>(hours);
    painter.setPen(Qt::NoPen);

    if (IsUnderRoof(openPlace))
    {
        // Rooms are as bright as their candles, everything below the ground only has a torch
        const bool isRoom = openPlace->GetKind() == POIKind::SHOP
                            || (openPlace->GetKind() == POIKind::INTERIOR
                                && static_cast<const Interior&>(*openPlace).GetType() < InteriorKind::CHAMBER);
        const double flicker = 1 + 0.02 * std::sin(seconds * 11) + 0.02 * std::sin(seconds * 17);
        QRadialGradient torch(rect.center(), rect.width() * 0.6 * flicker);
        torch.setColorAt(0, QColor(255, 180, 80, 25));
        torch.setColorAt(0.35, QColor(60, 30, 10, isRoom ? 20 : 70));
        torch.setColorAt(1, QColor(8, 4, 2, isRoom ? 130 : 225));
        painter.setBrush(torch);
        painter.drawRect(rect);
        return;
    }

    for (int i = 0; i < 4 && openPlace == nullptr; i++)   // the shadows of clouds
    {
        const QPointF at(rect.left() - 180 + std::fmod(seconds * (7 + i) + Chance(i) * rect.width() * 1.6, rect.width() + 360),
                         rect.top() + rect.height() * (0.15 + 0.23 * i));
        painter.save();
        painter.translate(at);
        painter.scale(1.7, 0.75);
        QRadialGradient cloud(QPointF(0, 0), 100);
        cloud.setColorAt(0, QColor(40, 30, 40, 60));
        cloud.setColorAt(1, QColor(40, 30, 40, 0));
        painter.setBrush(cloud);
        painter.drawEllipse(QPointF(0, 0), 100, 100);
        painter.restore();
    }

    if (openPlace != nullptr)
    {
        const POI* town = openPlace;
        while (town->GetParent() != nullptr)
            town = town->GetParent();
        DrawWeather(painter, rect, WeatherAt(now, town->GetBiome()), seconds);
    }
    else
    {
        for (const std::unique_ptr<Biome>& biome : map->GetBiomes())
        {
            QPolygonF outline;
            for (const Coordinate c : biome->GetOutline())
                outline.append(ToScreen(c));
            DrawWeather(painter, outline, WeatherAt(now, biome.get()), seconds);
        }
    }

    // The light: red when the sun goes up or down, blue at night
    const double dark = Darkness();
    painter.setPen(Qt::NoPen);
    if (dark <= 0)
        return;
    painter.fillRect(rect, QColor(235, 110, 40, static_cast<int>(60 * std::sin(dark * M_PI))));
    painter.fillRect(rect, QColor(14, 18, 56, static_cast<int>(135 * dark)));

    for (const std::unique_ptr<POI>& place : map->GetPois())   // and somebody lights the lamps
    {
        const bool hasLamps = openPlace != nullptr ? place->GetParent() == openPlace
                                                   : place->GetParent() == nullptr && (place->GetKind() == POIKind::CITY || place->GetKind() == POIKind::CASTLE);
        if (!hasLamps || place->GetKind() == POIKind::ENEMIES || place->IsHidden())   // light would give a secret away
            continue;
        const QPointF middle = ToScreen(place->GetCoordinates());
        const double radius = PinSize() * 2.7 * (1 + 0.03 * std::sin(seconds * 9 + middle.x()));
        QRadialGradient lamp(middle, radius);
        lamp.setColorAt(0, QColor(255, 200, 100, static_cast<int>(150 * dark)));
        lamp.setColorAt(1, QColor(255, 170, 60, 0));
        painter.setBrush(lamp);
        painter.drawEllipse(middle, radius, radius);
    }
}

// The middle of the biome, or the closest spot where no other biome covers its name
static Coordinate NamePosition(const Map& map, const Biome& biome)
{
    const Coordinate topLeft = biome.GetArea().GetTopLeft();
    const Coordinate bottomRight = biome.GetArea().GetBottomRight();
    const Coordinate middle{(topLeft.x + bottomRight.x) / 2, (topLeft.y + bottomRight.y) / 2};

    Coordinate best = middle;
    double bestDistance = 1e9;
    for (int x = topLeft.x; x <= bottomRight.x; x += 20)
    {
        for (int y = bottomRight.y; y <= topLeft.y; y += 20)
        {
            const double distance = std::hypot(x - middle.x, y - middle.y);
            if (distance < bestDistance && map.GetBiomeAt({x, y}) == &biome && map.GetBiomeAt({x - 50, y}) == &biome
                && map.GetBiomeAt({x + 50, y}) == &biome)
            {
                best = {x, y};
                bestDistance = distance;
            }
        }
    }
    return best;
}

void MapView::DrawBiomes(QPainter& painter) const
{
    QFont nameFont = font();
    nameFont.setItalic(true);
    nameFont.setPointSize(15);

    // First all biomes on their own picture, so they cover each other instead of mixing their colors
    QPixmap layer(size() * devicePixelRatioF());
    layer.setDevicePixelRatio(devicePixelRatioF());
    layer.fill(Qt::transparent);
    QPainter layerPainter(&layer);
    layerPainter.setRenderHint(QPainter::Antialiasing);
    QPolygonF selectedOutline;

    const auto& biomes = map->GetBiomes();
    for (int i = 0; i < static_cast<int>(biomes.size()); i++)
    {
        QPolygonF outline;
        for (const Coordinate c : biomes[i]->GetOutline())
            outline.append(ToScreen(c));

        const QColor color = BiomeColor(biomes[i]->GetKind());
        layerPainter.setPen(QPen(color.darker(190), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        layerPainter.setBrush(color);
        layerPainter.drawPolygon(outline);
        if (mode == Mode::DRAW_BIOMES && i == selected)
            selectedOutline = outline;
    }
    layerPainter.end();

    // Multiply works like watercolor: the parchment stays visible through the color
    // A picture can be dark or very detailed, there a thin color is easier to read.
    if (hasPicture)
        painter.setOpacity(0.45);
    else
        painter.setCompositionMode(QPainter::CompositionMode_Multiply);
    painter.drawPixmap(0, 0, layer);
    painter.setOpacity(1);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setPen(QPen(SELECTED, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(selectedOutline);

    // After all the colors, so no biome covers the name of another one
    for (const std::unique_ptr<Biome>& b : biomes)
    {
        DrawInkText(painter, ToScreen(NamePosition(*map, *b)), ToQt(b->GetName()), nameFont);
    }
}

void MapView::DrawRoads(QPainter& painter) const
{
    painter.setBrush(Qt::NoBrush);
    const std::vector<Road>& roads = map->GetRoads();
    for (const Way way : {Way::DIRT_PATH, Way::MAIN_ROAD})   // the main roads lie on top
    {
        for (int i = 0; i < static_cast<int>(roads.size()); i++)
        {
            if (roads[i].way != way)
                continue;
            QPolygonF line;
            for (const Coordinate c : roads[i].points)
                line.append(ToScreen(c));
            if (mode == Mode::DRAW_ROADS && i == selected)
            {
                painter.setPen(QPen(SELECTED, 11, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter.drawPolyline(line);
            }
            if (way == Way::MAIN_ROAD)
            {
                painter.setPen(QPen(INK, 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter.drawPolyline(line);
                painter.setPen(QPen(QColor("#e6cf9c"), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            }
            else
            {
                QPen dashes(QColor("#6e4322"), 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
                dashes.setDashPattern({2.4, 2.4});
                painter.setPen(dashes);
            }
            painter.drawPolyline(line);
        }
    }
}

void MapView::DrawPlaces(QPainter& painter) const
{
    QFont nameFont = font();
    nameFont.setBold(true);
    nameFont.setPointSize(11);

    // On a full map not every name fits. The name of the selected place and those of the towns come first,
    // the others appear when you zoom in.
    std::vector<QRectF> names;
    std::vector<std::pair<int, QPointF>> later;
    const auto& places = map->GetPois();
    for (int i = 0; i < static_cast<int>(places.size()); i++)
    {
        if (places[i]->GetParent() != openPlace)
            continue;   // it lies on another map
        const bool isUnknown = places[i]->IsHidden();
        if (isUnknown && mode == Mode::LOOK)
        {
            // The players only heard that there is something here
            if (places[i]->IsHinted())
            {
                painter.setOpacity(1);
                const QPointF spot = ToScreen(places[i]->GetCoordinates());
                painter.setPen(QPen(INK, 1.5, Qt::DashLine));
                painter.setBrush(QColor(250, 232, 196, 190));
                painter.drawEllipse(spot, 14, 14);
                DrawInkText(painter, spot, "?", TitleFont(15));
            }
            continue;
        }
        const bool isEnemies = places[i]->GetKind() == POIKind::ENEMIES;
        const bool isCleared = isEnemies && static_cast<const EnemySpot&>(*places[i]).IsCleared();
        painter.setOpacity(isCleared || isUnknown ? 0.5 : 1);   // unknown: only the creator sees it
        const QPointF middle = isDragging && i == draggedPlace ? mouse : ToScreen(places[i]->GetCoordinates());
        const bool isSelected = (mode == Mode::LOOK || mode == Mode::PLACE_POIS) && i == selected;

        const double size = PinSize();
        const QRectF pin(middle - QPointF(size, size), QSizeF(2 * size, 2 * size));
        IconFor(*places[i]).paint(&painter, pin.toRect());
        if (isSelected || isEnemies)   // enemies have a thin red edge, so you see the danger
        {
            painter.setPen(QPen(SELECTED, isSelected ? 4 : 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(pin);
        }
        later.push_back({i, middle + QPointF(0, size + 11)});
    }
    const auto rank = [&](int i) { return i == selected ? 0 : places[i]->GetKind() == POIKind::CITY ? 1 : 2; };
    std::stable_sort(later.begin(), later.end(), [&](const auto& a, const auto& b) { return rank(a.first) < rank(b.first); });
    for (const auto& [i, middle] : later)
    {
        const bool isUnknown = places[i]->IsHidden();
        const QString name = ToQt(places[i]->GetName()) + (isUnknown ? " (hidden)" : "");
        QRectF box(QPointF(), QFontMetricsF(nameFont).size(Qt::TextSingleLine, name));
        box.moveCenter(middle);
        if (std::any_of(names.begin(), names.end(), [&box](const QRectF& other) { return other.intersects(box); }))
            continue;
        names.push_back(box);
        painter.setOpacity(isUnknown ? 0.5 : 1);
        DrawInkText(painter, middle, name, nameFont);
    }
    painter.setOpacity(1);
}

void MapView::DrawParty(QPainter& painter) const
{
    if (spot)
    {
        const QPointF middle = ToScreen(*spot);
        painter.setPen(QPen(SELECTED, 4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(middle + QPointF(-9, -9), middle + QPointF(9, 9));
        painter.drawLine(middle + QPointF(-9, 9), middle + QPointF(9, -9));
        if (party)
        {
            painter.setPen(QPen(SELECTED, 2.5, Qt::DashLine));
            painter.drawLine(ToScreen(*party), middle);
        }
    }
    if (travellers.empty() && party)
        DrawBanner(painter, ToScreen(*party));

    // Everybody who is in the same spot stands together
    std::vector<const Traveller*> left;
    for (const Traveller& t : travellers)
        left.push_back(&t);
    while (!left.empty())
    {
        const Traveller& first = *left.front();
        const bool moves = first.isWalking && walking;
        std::vector<const Traveller*> together;
        std::vector<const Traveller*> others;
        for (const Traveller* t : left)
        {
            const bool isTogether = (t->isWalking && walking) == moves && t->position.x == first.position.x && t->position.y == first.position.y;
            (isTogether ? together : others).push_back(t);
        }
        left = others;

        QPointF position = ToScreen(first.position);
        if (moves)
        {
            const QRectF rect = MapRect();
            position = QPointF(rect.left() + rect.width() * walking->x() / MAP_WIDTH, rect.bottom() - rect.height() * walking->y() / MAP_HEIGHT);
            position.ry() -= std::abs(std::sin(alive.elapsed() / 90.0)) * 4;   // step, step, step
        }
        DrawBanner(painter, position);
        DrawFaces(painter, position + QPointF(38, 2), together);
    }
}

void MapView::DrawBanner(QPainter& painter, QPointF position) const
{
    // It stands next to the middle, so it doesn't cover the icon of a place
    const QPointF foot = position + QPointF(14, 8);
    painter.setPen(QPen(INK, 3.5, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(foot, foot - QPointF(0, 46));
    painter.setPen(QPen(INK, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(QColor("#b8382a"));
    const double wave = mode == Mode::LOOK ? std::sin(alive.elapsed() / 250.0) * 2.5 : 0;   // the wind
    painter.drawPolygon(QPolygonF({foot + QPointF(1, -46), foot + QPointF(32, -46 + wave), foot + QPointF(24, -36 + wave),
                                   foot + QPointF(32, -26 + wave), foot + QPointF(1, -26)}));
    painter.setBrush(QColor("#d9a441"));
    painter.drawEllipse(foot + QPointF(12, -36), 4.5, 4.5);
}

void MapView::DrawFaces(QPainter& painter, QPointF start, const std::vector<const Traveller*>& who) const
{
    constexpr double SIZE = 34;
    painter.setBrush(Qt::NoBrush);
    for (std::size_t i = 0; i < who.size(); i++)
    {
        const QRectF face(start.x() + i * (SIZE - 4) - SIZE / 2, start.y() - SIZE / 2, SIZE, SIZE);
        painter.drawPixmap(face, who[i]->face, who[i]->face.rect());
        if (who[i]->hasTurn)
        {
            painter.setPen(QPen(QColor("#ffcf4a"), 3));
            painter.drawEllipse(face.adjusted(-2, -2, 2, 2));
        }
    }
}

void MapView::DrawTravellersInside(QPainter& painter) const
{
    std::map<const POI*, std::vector<const Traveller*>> inside;   // by the building on this map, nullptr = in the street
    for (const Traveller& t : travellers)
    {
        const POI* building = nullptr;
        const POI* place = t.place;
        while (place != nullptr && place != openPlace)
        {
            building = place;
            place = place->GetParent();
        }
        if (place != nullptr)
            inside[building].push_back(&t);
    }
    for (const auto& [building, who] : inside)
    {
        const QRectF rect = Frame();
        const double half = (who.size() - 1) * 15.0;
        DrawFaces(painter, building != nullptr ? ToScreen(building->GetCoordinates()) + QPointF(-half, -PinSize() - 14)
                                               : QPointF(rect.center().x() - half, rect.bottom() - 34), who);
    }
}

// ---- The mouse ----

void MapView::mousePressEvent(QMouseEvent* event)
{
    if (map == nullptr || (event->button() != Qt::LeftButton && event->button() != Qt::RightButton))
        return;

    pressedAt = mouse = event->position();
    isMovingView = event->button() == Qt::RightButton;
    if (isMovingView)
        return;
    isPressed = true;
    if (mode == Mode::DRAW_BIOMES || mode == Mode::DRAW_ROADS)
    {
        drawing.clear();
        if (!filling)
            drawing.append(pressedAt);
    }
    else
        draggedPlace = PlaceAt(pressedAt);
}

void MapView::mouseMoveEvent(QMouseEvent* event)
{
    if (!(event->buttons() & (Qt::LeftButton | Qt::RightButton)))
        return;

    // While playing nothing is drawn or dragged, so the left button moves the map too
    if (mode == Mode::LOOK && isPressed && zoom > 1 && (event->position() - pressedAt).manhattanLength() >= QApplication::startDragDistance())
        isMovingView = true;
    if (isMovingView)
    {
        MoveView(mouse - event->position());
        mouse = event->position();
        return;
    }
    mouse = event->position();
    if (!drawing.isEmpty())
    {
        // A point every few pixels is enough, more only makes the save bigger
        if ((mouse - drawing.last()).manhattanLength() >= 6)
            drawing.append(ToScreen(ToMap(mouse)));
    }
    else if (mode == Mode::PLACE_POIS && draggedPlace >= 0
             && (mouse - pressedAt).manhattanLength() >= QApplication::startDragDistance())
        isDragging = true;
    update();
}

void MapView::mouseReleaseEvent(QMouseEvent* event)
{
    if (isMovingView)
    {
        isMovingView = false;
        isPressed = false;
        draggedPlace = -1;
        return;
    }
    if (!isPressed || event->button() != Qt::LeftButton)
        return;

    // Everything is cleared before the signals, because they can open a window
    const QPolygonF drawn = drawing;
    const int place = draggedPlace;
    const bool moved = isDragging;
    Coordinate position = ToMap(event->position());
    drawing.clear();
    draggedPlace = -1;
    isPressed = false;
    isDragging = false;
    update();

    if (mode == Mode::DRAW_ROADS)
    {
        std::vector<Coordinate> points;
        for (const QPointF& point : drawn)
            points.push_back(ToMap(point));
        if (points.size() > 2)   // less is only a click
            emit RoadDrawn(points);
    }
    else if (mode == Mode::DRAW_BIOMES)
    {
        const QRectF size = drawn.boundingRect();
        if (size.width() >= 15 && size.height() >= 15)
        {
            std::vector<Coordinate> outline;
            for (const QPointF& point : drawn)
                outline.push_back(ToMap(point));
            emit BiomeDrawn(CloseAlongEdge(outline));
            return;
        }
        const Biome* biome = map->GetBiomeAt(position);   // too small to be a drawing, so it was a click
        for (int i = 0; i < static_cast<int>(map->GetBiomes().size()); i++)
        {
            if (map->GetBiomes()[i].get() == biome)
                emit BiomeClicked(i);
        }
        if (filling && biome == nullptr)
            emit SpaceFilled(position);
    }
    else if (moved)
        emit PlaceMoved(place, position);
    else if (place >= 0)
        emit PlaceClicked(place);
    else
    {
        for (const std::unique_ptr<POI>& p : map->GetPois())   // a click on a question mark is exactly that spot
        {
            const QPointF distance = ToScreen(p->GetCoordinates()) - ToScreen(position);
            if (mode == Mode::LOOK && p->GetParent() == openPlace && p->IsHidden() && p->IsHinted()
                && std::hypot(distance.x(), distance.y()) <= 17)
                position = p->GetCoordinates();
        }
        emit SpotClicked(position);
    }
}

void MapView::mouseDoubleClickEvent(QMouseEvent* event)
{
    // The first click of the two already selected the place
    const int place = map != nullptr && (mode == Mode::LOOK || mode == Mode::PLACE_POIS) ? PlaceAt(event->position()) : -1;
    if (place >= 0)
        emit PlaceDoubleClicked(place);
}

} // namespace cforge
