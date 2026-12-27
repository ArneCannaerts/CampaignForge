#ifndef MAP_H
#define MAP_H

#include <QObject>
#include <memory>
#include <vector>

#include "world/area.h"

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
    void RemovePoi(const POI& p);

    //getters
    const std::vector<std::unique_ptr<Biome>>& GetBiomes() const;
    const std::vector<std::unique_ptr<POI>>& GetPois() const;
    const Biome* GetBiomeAt(Coordinate c) const;   // the one drawn last if they overlap, nullptr = none

private:

    std::vector<std::unique_ptr<POI>> pois;
    std::vector<std::unique_ptr<Biome>> biomes;

};

#endif // MAP_H
