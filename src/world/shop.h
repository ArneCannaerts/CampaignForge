#ifndef SHOP_H
#define SHOP_H

#include "poi.h"

namespace cforge
{

// Something that a shop sells: an item of the campaign, with the price that the creator asks for it
struct Ware
{
    ItemID item;
    int price;
};

// Vereiste 4: useful and correct inheritance (explain why)
// Shop erft van POI: een winkel staat in een stad of als koopman in de wildernis, en kan net als
// elke plek verborgen zijn en bewoners hebben. Ze voegt enkel toe wat er verkocht wordt en voor welke prijs.
class Shop : public POI
{
public:
    // Without a parent it lies on the map of the world, then it needs the biome
    Shop(const std::string& name, Coordinate position, const Biome* biome);

    void SetWares(const std::vector<Ware>& list);   // throws if an item is in it twice or a price is below 0
    const std::vector<Ware>& GetWares() const;

    std::string Describe() const override;
    bool IsSafeToRest() const override;
    POIKind GetKind() const override;

private:
    std::vector<Ware> wares;
};

} // namespace cforge

#endif // SHOP_H
