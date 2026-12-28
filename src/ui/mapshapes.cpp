#include "ui/mapshapes.h"

#include <QImage>
#include <QPainter>
#include <QPolygon>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "world/biome.h"
#include "world/map.h"

namespace cforge
{

// ---- Closing a line along the edge ----

static const int EDGE_DISTANCE = 15;   // this close to the edge counts as touching it

// Moves the point to the edge of the map if it is close to it, returns false if it isn't
static bool SnapToEdge(Coordinate& c)
{
    const int left = c.x, right = MAP_WIDTH - c.x, bottom = c.y, top = MAP_HEIGHT - c.y;
    const int closest = std::min({left, right, bottom, top});
    if (closest > EDGE_DISTANCE)
        return false;

    if (closest == left)
        c.x = 0;
    else if (closest == right)
        c.x = MAP_WIDTH;
    else if (closest == bottom)
        c.y = 0;
    else
        c.y = MAP_HEIGHT;
    return true;
}

// How far a point on the edge is when you walk around the map: bottom, right, top, left
static int EdgePosition(Coordinate c)
{
    if (c.y == 0)
        return c.x;
    if (c.x == MAP_WIDTH)
        return MAP_WIDTH + c.y;
    if (c.y == MAP_HEIGHT)
        return MAP_WIDTH + MAP_HEIGHT + (MAP_WIDTH - c.x);
    return 2 * MAP_WIDTH + MAP_HEIGHT + (MAP_HEIGHT - c.y);
}

static double AreaOf(const std::vector<Coordinate>& outline)
{
    double sum = 0;
    for (std::size_t i = 0; i < outline.size(); i++)
    {
        const Coordinate a = outline[i];
        const Coordinate b = outline[(i + 1) % outline.size()];
        sum += double(a.x) * b.y - double(b.x) * a.y;
    }
    return std::abs(sum) / 2;
}

std::vector<Coordinate> CloseAlongEdge(std::vector<Coordinate> line)
{
    Coordinate start = line.front();
    Coordinate end = line.back();
    if (!SnapToEdge(start) || !SnapToEdge(end))
        return line;
    line.insert(line.begin(), start);
    line.push_back(end);

    // From the end back to the start you can walk both ways around the map, past different corners
    const int around = 2 * (MAP_WIDTH + MAP_HEIGHT);
    auto distance = [around](int from, int to) { return ((to - from) % around + around) % around; };
    std::vector<Coordinate> corners = {{0, 0}, {MAP_WIDTH, 0}, {MAP_WIDTH, MAP_HEIGHT}, {0, MAP_HEIGHT}};
    const int from = EdgePosition(end);
    const int length = distance(from, EdgePosition(start));
    std::sort(corners.begin(), corners.end(), [&](Coordinate a, Coordinate b)
              { return distance(from, EdgePosition(a)) < distance(from, EdgePosition(b)); });

    std::vector<Coordinate> forward = line;
    std::vector<Coordinate> backward = line;
    for (const Coordinate c : corners)
    {
        if (distance(from, EdgePosition(c)) < length)
            forward.push_back(c);
    }
    for (auto c = corners.rbegin(); c != corners.rend(); ++c)
    {
        if (distance(from, EdgePosition(*c)) >= length)
            backward.push_back(*c);
    }
    return AreaOf(forward) <= AreaOf(backward) ? forward : backward;
}

// ---- From colored squares to an outline ----

// The map as squares of 1 by 1, each with the number of its area. y goes down here, like in an image.
struct Grid
{
    static const int WIDTH = MAP_WIDTH;
    static const int HEIGHT = MAP_HEIGHT;
    std::vector<int> cells = std::vector<int>(WIDTH * HEIGHT, 0);

    int Get(int x, int y) const
    {
        return x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT ? -1 : cells[y * WIDTH + x];
    }
};

// Every square with the same number that is connected to this one becomes 1 in the result
static Grid ConnectedCells(const Grid& grid, int startX, int startY)
{
    Grid result;
    const int number = grid.Get(startX, startY);
    std::vector<QPoint> todo = {{startX, startY}};
    while (!todo.empty())
    {
        const QPoint p = todo.back();
        todo.pop_back();
        if (grid.Get(p.x(), p.y()) != number || result.Get(p.x(), p.y()) != 0)
            continue;
        result.cells[p.y() * Grid::WIDTH + p.x()] = 1;
        for (const QPoint next : {QPoint(1, 0), QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)})
            todo.push_back(p + next);
    }
    return result;
}

// A bit bigger, so no parchment shows between two areas
static void Grow(Grid& grid)
{
    for (int step = 0; step < 3; step++)
    {
        const Grid old = grid;
        for (int y = 0; y < Grid::HEIGHT; y++)
        {
            for (int x = 0; x < Grid::WIDTH; x++)
            {
                if (old.Get(x - 1, y) == 1 || old.Get(x + 1, y) == 1 || old.Get(x, y - 1) == 1 || old.Get(x, y + 1) == 1)
                    grid.cells[y * Grid::WIDTH + x] = 1;
            }
        }
    }
}

// Leaves out points that are almost on a straight line between the ones around them
static void AddSimplified(const std::vector<QPoint>& points, std::size_t first, std::size_t last, std::vector<Coordinate>& result)
{
    const QPointF a = points[first];
    const QPointF line = QPointF(points[last]) - a;
    const double length = std::hypot(line.x(), line.y());
    double farthest = 0;
    std::size_t index = first;
    for (std::size_t i = first + 1; i < last; i++)
    {
        const QPointF p = QPointF(points[i]) - a;
        const double distance = length > 0 ? std::abs(line.x() * p.y() - line.y() * p.x()) / length
                                           : std::hypot(p.x(), p.y());
        if (distance > farthest)
        {
            farthest = distance;
            index = i;
        }
    }
    if (farthest > 1.5)
    {
        AddSimplified(points, first, index, result);
        AddSimplified(points, index, last, result);
    }
    else
        result.push_back({points[first].x(), MAP_HEIGHT - points[first].y()});
}

// Walks around the outside of the squares that are 1.
// shortcut: holes are not in the outline, the biomes inside have to be drawn on top (Map::MoveToBack)
static std::vector<Coordinate> OutlineOf(const Grid& grid)
{
    const auto first = std::find(grid.cells.begin(), grid.cells.end(), 1);
    if (first == grid.cells.end())
        return {};

    const int index = static_cast<int>(first - grid.cells.begin());
    const QPoint start(index % Grid::WIDTH, index / Grid::WIDTH);
    std::vector<QPoint> points = {start};
    QPoint position = start;
    QPoint direction(1, 0);   // the area stays on the right hand
    do
    {
        position += direction;
        points.push_back(position);

        const QPoint right(-direction.y(), direction.x());
        // The squares in front of us, left and right of the line we walk on
        auto isInside = [&](QPoint side)
        {
            const QPoint corner = position * 2 + direction + side;   // twice as big, so it stays whole
            return grid.Get((corner.x() - 1) / 2, (corner.y() - 1) / 2) == 1 && corner.x() > 0 && corner.y() > 0;
        };
        if (isInside(-right))
            direction = -right;
        else if (!isInside(right))
            direction = right;
    } while (position != start);

    std::vector<Coordinate> outline;
    AddSimplified(points, 0, points.size() / 2, outline);
    AddSimplified(points, points.size() / 2, points.size() - 1, outline);
    return outline;
}

// ---- The tools ----

std::vector<Coordinate> FindEmptySpace(const Map& map, Coordinate spot)
{
    QImage image(Grid::WIDTH, Grid::HEIGHT, QImage::Format_Grayscale8);
    image.fill(Qt::black);
    QPainter painter(&image);
    painter.setPen(Qt::white);
    painter.setBrush(Qt::white);
    for (const std::unique_ptr<Biome>& b : map.GetBiomes())
    {
        QPolygon polygon;
        for (const Coordinate c : b->GetOutline())
            polygon.append(QPoint(c.x, MAP_HEIGHT - c.y));
        painter.drawPolygon(polygon);
    }
    painter.end();

    Grid grid;
    for (int y = 0; y < Grid::HEIGHT; y++)
    {
        for (int x = 0; x < Grid::WIDTH; x++)
            grid.cells[y * Grid::WIDTH + x] = image.constScanLine(y)[x] > 0 ? 1 : 0;
    }

    const int x = std::clamp(spot.x, 0, Grid::WIDTH - 1);
    const int y = std::clamp(MAP_HEIGHT - spot.y, 0, Grid::HEIGHT - 1);
    if (grid.Get(x, y) != 0)
        return {};
    Grid space = ConnectedCells(grid, x, y);
    Grow(space);
    return OutlineOf(space);
}

std::vector<std::vector<Coordinate>> MakeRandomOutlines(int count)
{
    QRandomGenerator& random = *QRandomGenerator::global();

    // The middle of each area: of 20 random spots, take the one farthest from the other areas
    std::vector<QPointF> middles;
    auto distanceToClosest = [&middles](QPointF p)
    {
        double closest = 1e9;
        for (const QPointF m : middles)
            closest = std::min(closest, std::hypot(m.x() - p.x(), m.y() - p.y()));
        return closest;
    };
    for (int i = 0; i < count; i++)
    {
        QPointF best;
        double bestDistance = -1;
        for (int attempt = 0; attempt < 20; attempt++)
        {
            const QPointF p(random.bounded(Grid::WIDTH), random.bounded(Grid::HEIGHT));
            const double distance = distanceToClosest(p);
            if (distance > bestDistance)
            {
                best = p;
                bestDistance = distance;
            }
        }
        middles.push_back(best);
    }

    // Every square belongs to the closest middle. Bending the coordinates first makes the borders wavy.
    double waves[4];
    for (double& wave : waves)
        wave = random.bounded(6.28);
    Grid grid;
    for (int y = 0; y < Grid::HEIGHT; y++)
    {
        for (int x = 0; x < Grid::WIDTH; x++)
        {
            const QPointF p(x + 16 * std::sin(y / 32.0 + waves[0]) + 4 * std::sin(y / 9.0 + waves[1]),
                            y + 16 * std::sin(x / 32.0 + waves[2]) + 4 * std::sin(x / 9.0 + waves[3]));
            double closest = 1e9;
            for (int i = 0; i < count; i++)
            {
                const double distance = std::hypot(middles[i].x() - p.x(), middles[i].y() - p.y());
                if (distance < closest)
                {
                    closest = distance;
                    grid.cells[y * Grid::WIDTH + x] = i;
                }
            }
        }
    }

    // Bending can split off a small piece, so keep the biggest piece of every area
    std::vector<std::vector<Coordinate>> outlines(count);
    std::vector<int> biggest(count, 0);
    Grid done;
    for (int y = 0; y < Grid::HEIGHT; y++)
    {
        for (int x = 0; x < Grid::WIDTH; x++)
        {
            if (done.Get(x, y) != 0)
                continue;
            Grid piece = ConnectedCells(grid, x, y);
            int size = 0;
            for (std::size_t i = 0; i < piece.cells.size(); i++)
            {
                size += piece.cells[i];
                done.cells[i] |= piece.cells[i];
            }
            const int area = grid.Get(x, y);
            if (size <= biggest[area])
                continue;
            biggest[area] = size;
            Grow(piece);
            outlines[area] = OutlineOf(piece);
        }
    }
    outlines.erase(std::remove_if(outlines.begin(), outlines.end(),
                                  [](const std::vector<Coordinate>& o) { return o.size() < 3; }),
                   outlines.end());
    return outlines;
}

} // namespace cforge
