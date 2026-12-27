#ifndef MAPVIEW_H
#define MAPVIEW_H

#include <QPixmap>
#include <QPolygonF>
#include <QWidget>
#include <vector>

#include "world/area.h"

class Map;

// Shows the map of a campaign on parchment: the biomes and the places.
// The editor also uses it to draw biomes and to put places on the map. MapView only tells what was
// drawn or clicked, the screen around it changes the campaign.
class MapView : public QWidget
{
    Q_OBJECT

public:
    enum class Mode
    {
        LOOK,           // only click on places
        DRAW_BIOMES,    // hold the mouse button and draw around an area
        PLACE_POIS      // click on an empty spot for a new place, drag a place to move it
    };

    explicit MapView(Mode mode, QWidget* parent = nullptr);

    void SetMap(const Map* map);     // the campaign owns the map, it has to stay alive while it is shown
    void SetSelected(int row);       // highlights a biome while drawing biomes, otherwise a place (-1 = none)

signals:
    void BiomeDrawn(const std::vector<Coordinate>& outline);
    void BiomeClicked(int row);
    void PlaceClicked(int row);
    void PlaceMoved(int row, Coordinate position);
    void SpotClicked(Coordinate position);   // a spot without a place

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRectF MapRect() const;   // where the parchment is drawn, in the middle of this widget
    QPointF ToScreen(Coordinate c) const;
    Coordinate ToMap(QPointF point) const;   // stays inside the map
    int PlaceAt(QPointF point) const;        // -1 = no place there

    void DrawBiomes(QPainter& painter) const;
    void DrawPlaces(QPainter& painter) const;

    Mode mode;
    const Map* map = nullptr;
    int selected = -1;

    QPixmap parchment;
    QPixmap scaledParchment;   // in the size it was drawn last, scaling it every time is slow

    QPolygonF drawing;         // the line that is being drawn now
    QPointF pressedAt;
    QPointF mouse;
    int draggedPlace = -1;
    bool isDragging = false;
};

#endif // MAPVIEW_H
