#ifndef POI_H
#define POI_H

#include "area.h"
#include <string>

class Biome;

// Vereiste 8: useful and correct abstract base class
// POI is abstract door Describe() en IsSafeToRest(). Elk soort plek (City, Castle, Dungeon)
// beschrijft zichzelf en bepaalt zelf of je er veilig kan rusten, dus een algemene POI bestaat
// niet.
// Which kind of point of interest this is, so a saved campaign knows which fields to write and
// which class to create again when loading.
enum class POIKind
{
    CITY,
    CASTLE,
    DUNGEON
};

inline std::string ToString(POIKind value)
{
    switch (value)
    {
    case POIKind::CITY: return "City";
    case POIKind::CASTLE: return "Castle";
    case POIKind::DUNGEON: return "Dungeon";
    }
    return "Unknown";
}

class POI
{
public:

    virtual ~POI() = default;

    //poi specific
    virtual std::string Describe() const = 0;
    virtual bool IsSafeToRest() const = 0;
    virtual POIKind GetKind() const = 0;

    //getters
    const std::string& GetName() const;
    Coordinate GetCoordinates() const;
    const Biome* GetBiome() const;

protected:
    POI(const std::string& name, Coordinate position, const Biome* biome);

private:
    const Biome* biome = nullptr;
    Coordinate position;
    std::string name;
};

#endif // POI_H
