#ifndef MAP_H
#define MAP_H

#include <QObject>
#include <memory>
#include <vector>

//forward declarations
class POI;
class Biome;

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

private:

    std::vector<std::unique_ptr<POI>> pois;
    std::vector<std::unique_ptr<Biome>> biomes;

};

#endif // MAP_H
