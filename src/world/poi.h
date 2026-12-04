#ifndef POI_H
#define POI_H

#include "area.h"
#include <string>

class Biome;

class POI
{
public:

    virtual ~POI() = default;

    //poi specific
    virtual std::string Describe() const = 0;
    virtual bool IsSafeToRest() const = 0;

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
