#ifndef BIOME_H
#define BIOME_H

#include "area.h"
#include <optional>
#include <string>
#include <vector>

namespace cforge
{

// Vereiste 8: useful and correct abstract base class
// Biome is abstract door de pure virtuele functies TravelCostMultiplier() en EncounterChance().
// Elk soort biome (Forest, Mountains, ...) berekent die zelf, een algemene 'Biome' zonder eigen
// waarden bestaat niet.
// Which kind of biome this is. Saving a campaign needs it to know which fields to write and which
// class to create again when loading.
enum class BiomeKind
{
    FOREST,
    MOUNTAINS,
    CAVES,
    JUNGLE,
    DESERT,
    SNOW,
    PLAINS,
    SWAMP,
    COAST,
    VOLCANIC
};

inline std::string ToString(BiomeKind value)
{
    switch (value)
    {
    case BiomeKind::FOREST: return "Forest";
    case BiomeKind::MOUNTAINS: return "Mountains";
    case BiomeKind::CAVES: return "Caves";
    case BiomeKind::JUNGLE: return "Jungle";
    case BiomeKind::DESERT: return "Desert";
    case BiomeKind::SNOW: return "Snow";
    case BiomeKind::PLAINS: return "Plains";
    case BiomeKind::SWAMP: return "Swamp";
    case BiomeKind::COAST: return "Coast";
    case BiomeKind::VOLCANIC: return "Volcanic";
    }
    return "Unknown";
}

class Biome
{
public:
    virtual ~Biome() = default;

    const std::string& GetName() const;
    void SetName(const std::string& name);   // must not be empty

    // Own land of a custom campaign: its own name and numbers. The kind still gives its colour and scenery.
    void SetOwnKind(const std::string& kindName, std::optional<float> travelCost, std::optional<float> danger);
    const std::string& GetOwnKindName() const;   // empty = the normal kind
    std::optional<float> GetOwnTravelCost() const;
    std::optional<float> GetOwnDanger() const;
    std::string KindName() const;
    float TravelCost() const;    // own number, or that of the kind
    float Danger() const;        // the chance of an encounter
    const Area& GetArea() const;   // the smallest rectangle around the outline

    // The line around the biome, as the creator drew it on the map. Without one it is a rectangle.
    const std::vector<Coordinate>& GetOutline() const;
    void SetOutline(const std::vector<Coordinate>& points);   // throws if it is only a point or a line
    bool Contains(Coordinate c) const;

    virtual float TravelCostMultiplier() const = 0;
    virtual float EncounterChance() const = 0;
    virtual BiomeKind GetKind() const = 0;

protected:
    // Vereiste 10: no mistake in object-oriented programming
    // Protected constructor: een Biome kan enkel door een afgeleide klasse opgebouwd worden.
    // Samen met de virtuele destructor voorkomt dit fouten bij het gebruik van de basisklasse.
    Biome(const std::string& name, Area area);

private:
    std::string ownKindName;
    std::optional<float> ownTravelCost;
    std::optional<float> ownDanger;
    std::string name;
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition: een Biome heeft een Area (het gebied dat het inneemt) als lidvariabele.
    // De Area hoort bij die ene Biome en leeft en sterft ermee.
    Area area;
    std::vector<Coordinate> outline;
};

} // namespace cforge

#endif // BIOME_H
