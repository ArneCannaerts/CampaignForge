#ifndef BIOME_H
#define BIOME_H

#include "area.h"
#include <string>

// Vereiste 8: useful and correct abstract base class
// Biome is abstract door de pure virtuele functies TravelCostMultiplier() en EncounterChance().
// Elk soort biome (Forest, Mountains, ...) berekent die zelf, een algemene 'Biome' zonder eigen
// waarden bestaat niet.
class Biome
{
public:
    virtual ~Biome() = default;

    const std::string& GetName() const;
    const Area& GetArea() const;

    virtual float TravelCostMultiplier() const = 0;
    virtual float EncounterChance() const = 0;

protected:
    // Vereiste 10: no mistake in object-oriented programming
    // Protected constructor: een Biome kan enkel door een afgeleide klasse opgebouwd worden.
    // Samen met de virtuele destructor voorkomt dit fouten bij het gebruik van de basisklasse.
    Biome(const std::string& name, Area area);

private:
    std::string name;
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition: een Biome heeft een Area (het gebied dat het inneemt) als lidvariabele.
    // De Area hoort bij die ene Biome en leeft en sterft ermee.
    Area area;
};

#endif // BIOME_H