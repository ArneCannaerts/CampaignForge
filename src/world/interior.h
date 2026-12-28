#ifndef INTERIOR_H
#define INTERIOR_H

#include "poi.h"

namespace cforge
{

enum class InteriorKind
{
    INN,
    SHOP,
    TEMPLE,
    HOUSE,
    HALL,
    CHAMBER,
    CELLAR
};

inline std::string ToString(InteriorKind value)
{
    switch (value)
    {
    case InteriorKind::INN: return "Inn";
    case InteriorKind::SHOP: return "Shop";
    case InteriorKind::TEMPLE: return "Temple";
    case InteriorKind::HOUSE: return "House";
    case InteriorKind::HALL: return "Hall";
    case InteriorKind::CHAMBER: return "Chamber";
    case InteriorKind::CELLAR: return "Cellar";
    }
    return "Unknown";
}

// Vereiste 4: useful and correct inheritance (explain why)
// Interior erft van POI en krijgt zo bewoners, vijanden en voorwerpen gratis. Het voegt enkel toe
// wat voor ruimte het is. De biome komt van de plek waar het in ligt.
class Interior : public POI
{
public:
    // The position is on the map of the place it lies in
    Interior(const std::string& name, Coordinate position, const POI* parent, InteriorKind type);

    InteriorKind GetType() const;

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;

private:
    InteriorKind type;
};

} // namespace cforge

#endif // INTERIOR_H
