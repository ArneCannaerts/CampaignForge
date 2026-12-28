#include "world/route.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "world/biome.h"
#include "world/map.h"

namespace cforge
{

static constexpr double STEP = 20;       // the wilderness is walked in pieces of this size
static constexpr double JUNCTION = 15;   // roads that come this close to each other are connected

double Distance(Coordinate a, Coordinate b)
{
    return std::hypot(b.x - a.x, b.y - a.y);
}

// Vereiste 43: 2 useful (modern) call-by-references
// route wordt by reference meegegeven, zodat elke stap zijn uren en gevaar bij dezelfde route
// optelt en zichzelf toevoegt. Met een kopie zou alles verloren gaan.
static void AddStep(Route& route, const Map& map, Coordinate from, Coordinate to, Way way)
{
    const double distance = Distance(from, to);
    const Biome* biome = map.GetBiomeAt({(from.x + to.x) / 2, (from.y + to.y) / 2});
    const double slow = biome != nullptr ? biome->TravelCostMultiplier() : 1;
    switch (way)
    {
    case Way::MAIN_ROAD:
        route.hours += distance / 60;
        break;
    case Way::DIRT_PATH:
        route.hours += distance / 40;
        route.danger += distance / 1000;
        break;
    case Way::WILDERNESS:
        route.hours += distance / 30 * slow;
        route.danger += distance / 100 * (0.15 + (biome != nullptr ? biome->EncounterChance() : 0.05));
        break;
    }
    route.steps.push_back({to, way});
}

static void AddLine(Route& route, const Map& map, Coordinate from, Coordinate to, Way way)
{
    const int count = std::max(1, static_cast<int>(std::ceil(Distance(from, to) / STEP)));
    Coordinate last = from;
    for (int i = 1; i <= count; i++)
    {
        const Coordinate next{from.x + (to.x - from.x) * i / count, from.y + (to.y - from.y) * i / count};
        AddStep(route, map, last, next, way);
        last = next;
    }
}

// Dijkstra over all the points of the roads. Between the roads you walk through the wilderness, and that
// counts as much longer, so the route stays on a road where it can.
static Route FollowRoads(const Map& map, Coordinate from, Coordinate to, bool withMainRoads)
{
    struct Point
    {
        Coordinate position;
        int road;      // -1 = the start or the end
        double cost = std::numeric_limits<double>::infinity();
        int previous = -1;
        Way way = Way::WILDERNESS;   // from the previous one
        bool isDone = false;
    };
    std::vector<Point> points = {{from, -1}, {to, -1}};
    const std::vector<Road>& roads = map.GetRoads();
    for (int r = 0; r < static_cast<int>(roads.size()); r++)
    {
        if (roads[r].way == Way::MAIN_ROAD && !withMainRoads)
            continue;
        for (const Coordinate c : roads[r].points)
            points.push_back({c, r});
    }

    points[0].cost = 0;
    while (!points[1].isDone)
    {
        int now = -1;
        for (int i = 0; i < static_cast<int>(points.size()); i++)
        {
            if (!points[i].isDone && (now < 0 || points[i].cost < points[now].cost))
                now = i;
        }
        points[now].isDone = true;
        for (int i = 0; i < static_cast<int>(points.size()); i++)
        {
            const double distance = Distance(points[now].position, points[i].position);
            const bool isRoad = points[now].road >= 0 && points[now].road == points[i].road && std::abs(i - now) == 1;
            if (!isRoad && now > 1 && i > 1 && distance > JUNCTION)
                continue;
            const Way way = isRoad ? roads[points[i].road].way : Way::WILDERNESS;
            const double cost = points[now].cost + distance * (way == Way::MAIN_ROAD ? 1 : way == Way::DIRT_PATH ? 1.6 : 5);
            if (!points[i].isDone && cost < points[i].cost)
            {
                points[i].cost = cost;
                points[i].previous = now;
                points[i].way = way;
            }
        }
    }

    std::vector<const Point*> path;
    for (int i = 1; i > 0; i = points[i].previous)
        path.insert(path.begin(), &points[i]);
    Route route;
    Coordinate last = from;
    double tollRoad = 0;
    for (const Point* p : path)
    {
        const double distance = Distance(last, p->position);
        // A few steps from the gate to the road are not a journey through the wilderness
        const Way way = p->way == Way::WILDERNESS && distance <= JUNCTION * 2 ? Way::DIRT_PATH : p->way;
        AddLine(route, map, last, p->position, way);
        if (p->way != Way::WILDERNESS)
            route.best = std::min(route.best, p->way);
        if (way == Way::MAIN_ROAD)
            tollRoad += distance;
        last = p->position;
    }
    route.toll = static_cast<int>(std::ceil(tollRoad / 100));
    return route;
}

std::vector<Route> FindRoutes(const Map& map, Coordinate from, Coordinate to)
{
    std::vector<Route> routes;
    const Route main = FollowRoads(map, from, to, true);
    if (main.best == Way::MAIN_ROAD)
        routes.push_back(main);
    const Route path = FollowRoads(map, from, to, false);
    if (path.best == Way::DIRT_PATH)
        routes.push_back(path);
    Route straight;
    AddLine(straight, map, from, to, Way::WILDERNESS);
    routes.push_back(straight);
    return routes;
}

} // namespace cforge
