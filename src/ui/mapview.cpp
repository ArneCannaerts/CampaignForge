#include "ui/mapview.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/map.h"
#include "world/poi.h"

static const QColor INK(62, 36, 18);
static const QColor SELECTED(170, 30, 20);
static const double PIN_SIZE = 15;   // from the middle of a place to its edge

static QColor BiomeColor(BiomeKind kind)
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
}

void MapView::SetMap(const Map* newMap)
{
    map = newMap;
    selected = -1;
    update();
}

void MapView::SetSelected(int row)
{
    selected = row;
    update();
}

// ---- From map to screen and back ----

QRectF MapView::MapRect() const
{
    const QSizeF size = QSizeF(MAP_WIDTH, MAP_HEIGHT).scaled(QSizeF(this->size()), Qt::KeepAspectRatio);
    return QRectF((width() - size.width()) / 2, (height() - size.height()) / 2, size.width(), size.height());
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
        const QPointF distance = ToScreen(map->GetPois()[i]->GetCoordinates()) - point;
        if (std::hypot(distance.x(), distance.y()) <= PIN_SIZE + 3)
            return i;
    }
    return -1;
}

// ---- Drawing ----

void MapView::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRect rect = MapRect().toRect();
    const QSize pixels = rect.size() * devicePixelRatioF();   // sharp on a scaled Windows desktop too
    if (scaledParchment.size() != pixels)
        scaledParchment = parchment.scaled(pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    painter.drawPixmap(rect, scaledParchment);

    if (map == nullptr)
        return;
    painter.setClipRect(rect);
    DrawBiomes(painter);
    DrawPlaces(painter);

    painter.setPen(QPen(SELECTED, 2.5, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(drawing);
}

// Text in ink, with a light edge so it can be read on every biome
static void DrawInkText(QPainter& painter, QPointF middle, const QString& text, const QFont& font)
{
    const QFontMetricsF metrics(font);
    QPainterPath path;
    path.addText(middle.x() - metrics.horizontalAdvance(text) / 2, middle.y() + metrics.ascent() / 2 - 1, font, text);
    painter.strokePath(path, QPen(QColor(250, 232, 196, 210), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.fillPath(path, INK);
}

void MapView::DrawBiomes(QPainter& painter) const
{
    QFont nameFont = font();
    nameFont.setItalic(true);
    nameFont.setPointSize(13);

    const auto& biomes = map->GetBiomes();
    for (int i = 0; i < static_cast<int>(biomes.size()); i++)
    {
        QPolygonF outline;
        for (const Coordinate c : biomes[i]->GetOutline())
            outline.append(ToScreen(c));

        const QColor color = BiomeColor(biomes[i]->GetKind());
        const bool isSelected = mode == Mode::DRAW_BIOMES && i == selected;

        // Multiply works like watercolor: the parchment stays visible through the color
        painter.setCompositionMode(QPainter::CompositionMode_Multiply);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPolygon(outline);
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        painter.setPen(QPen(isSelected ? SELECTED : color.darker(190), isSelected ? 3 : 2, Qt::SolidLine, Qt::RoundCap,
                            Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPolygon(outline);
    }
    // After all the colors, so no biome covers the name of another one
    for (const std::unique_ptr<Biome>& b : biomes)
    {
        const Coordinate topLeft = b->GetArea().GetTopLeft();
        const Coordinate bottomRight = b->GetArea().GetBottomRight();
        DrawInkText(painter, (ToScreen(topLeft) + ToScreen(bottomRight)) / 2, ToQt(b->GetName()), nameFont);
    }
}

// A small symbol per kind of place, drawn around (0, 0)
static QPainterPath PlaceSymbol(POIKind kind)
{
    QPainterPath path;
    switch (kind)
    {
    case POIKind::CITY:   // a house
        path.addPolygon(QList<QPointF>{{-8, 0}, {0, -8}, {8, 0}, {5, 0}, {5, 7}, {-5, 7}, {-5, 0}, {-8, 0}});
        break;
    case POIKind::CASTLE:   // a tower with battlements
        path.addPolygon(QList<QPointF>{{-7, 7}, {-7, -7}, {-4, -7}, {-4, -4}, {-1.5, -4}, {-1.5, -7}, {1.5, -7},
                                        {1.5, -4}, {4, -4}, {4, -7}, {7, -7}, {7, 7}, {-7, 7}});
        break;
    case POIKind::DUNGEON:   // a gate
        path.moveTo(-7, 7);
        path.lineTo(-7, -1);
        path.arcTo(-7, -8, 14, 14, 180, -180);
        path.lineTo(7, 7);
        path.closeSubpath();
        break;
    }
    return path;
}

void MapView::DrawPlaces(QPainter& painter) const
{
    QFont nameFont = font();
    nameFont.setBold(true);
    nameFont.setPointSize(10);

    const auto& places = map->GetPois();
    for (int i = 0; i < static_cast<int>(places.size()); i++)
    {
        const QPointF middle = isDragging && i == draggedPlace ? mouse : ToScreen(places[i]->GetCoordinates());
        const bool isSelected = mode != Mode::DRAW_BIOMES && i == selected;

        painter.setPen(QPen(isSelected ? SELECTED : INK, isSelected ? 4 : 2));
        painter.setBrush(QColor(250, 232, 196));
        painter.drawEllipse(middle, PIN_SIZE, PIN_SIZE);
        painter.fillPath(PlaceSymbol(places[i]->GetKind()).translated(middle), isSelected ? SELECTED : INK);
        DrawInkText(painter, middle + QPointF(0, PIN_SIZE + 11), ToQt(places[i]->GetName()), nameFont);
    }
}

// ---- The mouse ----

void MapView::mousePressEvent(QMouseEvent* event)
{
    if (map == nullptr || event->button() != Qt::LeftButton)
        return;

    pressedAt = mouse = event->position();
    if (mode == Mode::DRAW_BIOMES)
    {
        drawing.clear();
        drawing.append(pressedAt);
    }
    else
        draggedPlace = PlaceAt(pressedAt);
}

void MapView::mouseMoveEvent(QMouseEvent* event)
{
    if (!(event->buttons() & Qt::LeftButton))
        return;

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
    if (map == nullptr || event->button() != Qt::LeftButton)
        return;

    // Everything is cleared before the signals, because they can open a window
    const QPolygonF drawn = drawing;
    const int place = draggedPlace;
    const bool moved = isDragging;
    const Coordinate position = ToMap(event->position());
    drawing.clear();
    draggedPlace = -1;
    isDragging = false;
    update();

    if (mode == Mode::DRAW_BIOMES)
    {
        const QRectF size = drawn.boundingRect();
        if (size.width() >= 15 && size.height() >= 15)
        {
            std::vector<Coordinate> outline;
            for (const QPointF& point : drawn)
                outline.push_back(ToMap(point));
            emit BiomeDrawn(outline);
            return;
        }
        const Biome* biome = map->GetBiomeAt(position);   // too small to be a drawing, so it was a click
        for (int i = 0; i < static_cast<int>(map->GetBiomes().size()); i++)
        {
            if (map->GetBiomes()[i].get() == biome)
                emit BiomeClicked(i);
        }
    }
    else if (moved)
        emit PlaceMoved(place, position);
    else if (place >= 0)
        emit PlaceClicked(place);
    else
        emit SpotClicked(position);
}
