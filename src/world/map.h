#ifndef MAP_H
#define MAP_H

#include <QObject>
#include <memory>
#include <string>
#include <vector>

#include "world/area.h"
#include "world/route.h"

namespace cforge
{

//forward declarations
class POI;
class Biome;

// The size of every map. Coordinates start at the bottom left, y goes up.
constexpr int MAP_WIDTH = 1000;
constexpr int MAP_HEIGHT = 563;   // the same shape as assets/map.png

class Map : public QObject
{
    Q_OBJECT
public:
    Map();
    ~Map() override;   // defined in the cpp: the unique_ptr members need the full POI and Biome types

    Biome& AddBiome(std::unique_ptr<Biome> b);
    POI& AddPoi(std::unique_ptr<POI> p);
    void RemoveBiome(const Biome& b);   // throws if a POI lies in it
    void RemovePoi(const POI& p);       // throws if another place lies inside it
    void MoveToBack(const Biome& b);    // the other biomes are drawn over it

    // The roads on the map of the world, drawn by the creator
    void AddRoad(const Road& road);   // throws if it has no length
    void RemoveRoad(int row);
    const std::vector<Road>& GetRoads() const;

    // The picture of the world: "uploads/<file>", or empty for the standard parchment
    void SetMapImage(const std::string& image);
    const std::string& GetMapImage() const;

    //getters
    const std::vector<std::unique_ptr<Biome>>& GetBiomes() const;
    const std::vector<std::unique_ptr<POI>>& GetPois() const;
    std::vector<POI*> GetPlacesInside(const POI* outer) const;   // nullptr = the places on the map itself
    const Biome* GetBiomeAt(Coordinate c) const;   // the one drawn last if they overlap, nullptr = none

private:

    std::vector<std::unique_ptr<POI>> pois;
    std::vector<std::unique_ptr<Biome>> biomes;
    std::vector<Road> roads;
    std::string mapImage;

};

} // namespace cforge

#endif // MAP_H
