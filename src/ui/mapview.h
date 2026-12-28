#ifndef MAPVIEW_H
#define MAPVIEW_H

#include <QElapsedTimer>
#include <QPixmap>
#include <QPolygonF>
#include <QStringList>
#include <QTimer>
#include <QWidget>
#include <optional>
#include <string>
#include <vector>

#include "world/area.h"
#include "world/biome.h"
#include "world/route.h"

namespace cforge
{

class Map;
class POI;
enum class Weather;

QColor BiomeColor(BiomeKind kind);   // on the map, and for the scenery of a fight

// Shows the map of a campaign on parchment: the biomes and the places. It can also show the inside of
// a place. If the creator uploaded a picture it shows that instead, in the game without the biomes on it.
// The editor also uses it to draw biomes and to put places on the map. MapView only tells what was
// drawn or clicked, the screen around it changes the campaign.
// While playing the map is alive: day and night, weather, people and carts on the road.
// Vereiste 56: meaningful usage of a GUI (not just a screen that shows some text and a textfield)
// MapView is een zelf getekende, interactieve kaart: de maker tekent er biomes en wegen op en
// sleept plaatsen, de spelers klikken erop om te reizen.
// Vereiste 60: a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above)
// De kaart leeft tijdens het spelen: dag en nacht, weer per biome, een vaandel dat de route
// afwandelt, karren, dorpelingen en vogels, allemaal zelf getekend en geanimeerd met QPainter.
class MapView : public QWidget
{
    Q_OBJECT

public:
    enum class Mode
    {
        LOOK,           // only click on places
        DRAW_BIOMES,    // hold the mouse button and draw around an area
        PLACE_POIS,     // click on an empty spot for a new place, drag a place to move it
        DRAW_ROADS      // hold the mouse button and draw a line
    };

    explicit MapView(Mode mode, QWidget* parent = nullptr);

    void SetFilling(bool filling);   // while drawing biomes: a click fills the empty space
    void SetMap(const Map* map);     // the campaign owns the map, it has to stay alive while it is shown
    void OpenPlace(const POI* place);   // shows the map inside this place, nullptr = the world
    void SetParty(std::optional<Coordinate> position);      // a banner on the map of the world
    // Somebody who plays, drawn where they are. A banner on the world shows every part of the group.
    struct Traveller
    {
        QPixmap face;
        Coordinate position;
        const POI* place;       // nullptr = in the wild
        bool hasTurn = false;   // gets a gold ring
        bool isWalking = false; // moves along during Walk
    };
    void SetTravellers(const std::vector<Traveller>& travellers);
    void SetSpot(std::optional<Coordinate> position);       // a cross on the map of the world
    void SetHours(double hours);     // the time in the world, for the light and the weather
    void SetStreetTalk(const QStringList& lines);           // what people call out inside a town
    // The banner walks over the map while the time goes by. Returns when it has arrived.
    void Walk(const std::vector<Coordinate>& points, double fromHours, double toHours);
    void SetSelected(int row);       // highlights a biome or road while drawing those, otherwise a place (-1 = none).
                                     // A row is the position in the list of the map

signals:
    void BiomeDrawn(const std::vector<Coordinate>& outline);
    void BiomeClicked(int row);
    void RoadDrawn(const std::vector<Coordinate>& points);
    void SpaceFilled(Coordinate position);   // with the fill tool
    void PlaceClicked(int row);
    void PlaceMoved(int row, Coordinate position);
    void SpotClicked(Coordinate position);   // a spot without a place
    void PlaceDoubleClicked(int row);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;   // zooms in and out

private:
    QRectF Frame() const;     // the part of this widget that shows the map, in the middle
    QRectF MapRect() const;   // where the whole parchment would be drawn, bigger than the frame after zooming in
    void ZoomTo(double newZoom, QPointF fixed);   // the spot at 'fixed' stays where it is
    void MoveView(QPointF distance);              // in pixels, never past the edge
    QPointF ToScreen(Coordinate c) const;
    Coordinate ToMap(QPointF point) const;   // stays inside the map
    int PlaceAt(QPointF point) const;        // -1 = no place there

    void LoadMapImage();       // when another map is shown than before
    double PinSize() const;    // from the middle of a place to its edge
    void DrawBiomes(QPainter& painter) const;
    void DrawRoads(QPainter& painter) const;
    void DrawPlaces(QPainter& painter) const;
    void DrawParty(QPainter& painter) const;
    void DrawBanner(QPainter& painter, QPointF position) const;
    void DrawFaces(QPainter& painter, QPointF start, const std::vector<const Traveller*>& who) const;   // in a row
    void DrawTravellersInside(QPainter& painter) const;   // on the map of a place
    void DrawStill(QPainter& painter);          // everything that doesn't move
    void Changed();                             // draws that again

    // What moves. 'seconds' is how long the map has been alive.
    double Darkness() const;                    // 0 = day, 1 = night
    void DrawTraffic(QPainter& painter, double seconds) const;   // carts, smoke and birds
    void DrawPeople(QPainter& painter, double seconds) const;    // inside a town
    void DrawWeather(QPainter& painter, const QPolygonF& area, Weather weather, double seconds) const;
    void DrawSky(QPainter& painter, double seconds) const;       // clouds, weather and light

    Mode mode;
    bool filling = false;
    const Map* map = nullptr;
    int selected = -1;
    std::optional<Coordinate> party;
    std::optional<Coordinate> spot;
    std::vector<Traveller> travellers;

    const POI* openPlace = nullptr;   // the place we look inside, nullptr = the world

    QPixmap parchment;         // or the picture that the creator uploaded
    bool hasPicture = false;        // the map is a picture, not the standard parchment
    std::string mapImage;      // which picture that is, empty = the standard parchment
    double hours = 12;
    QStringList streetTalk;
    QTimer heartbeat;          // only while playing
    QElapsedTimer alive;
    QPixmap still;             // what doesn't move, because drawing that every time is slow
    std::optional<QPointF> walking;   // where the banner is now, in the coordinates of the map

    QPixmap scaledParchment;   // in the size it was drawn last, scaling it every time is slow

    double zoom = 1;
    QPointF view;              // how far the map is moved, in pixels

    QPolygonF drawing;         // the line that is being drawn now
    QPointF pressedAt;
    QPointF mouse;
    int draggedPlace = -1;
    bool isPressed = false;    // the second click of a double click doesn't count as a press
    bool isDragging = false;
    bool isMovingView = false; // by dragging the map itself, or with the right mouse button
};

} // namespace cforge

#endif // MAPVIEW_H
