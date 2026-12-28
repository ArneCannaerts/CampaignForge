#include "area.h"
#include <stdexcept>

namespace cforge
{

Area::Area(Coordinate topLeft, Coordinate bottomRight)
{
    if (topLeft.x >= bottomRight.x)
    {
        throw std::invalid_argument("left x coordinate can't be bigger than or equal to right x coordinate");
    }
    if (topLeft.y <= bottomRight.y)
    {
        throw std::invalid_argument("left y coordinate can't be smaller than or equal to right y coordinate");
    }

    this->topLeft = topLeft;
    this->bottomRight = bottomRight;
}

bool Area::Contains(Coordinate c) const
{
    return (c.x >= topLeft.x && c.x <= bottomRight.x) && (c.y <= topLeft.y && c.y >= bottomRight.y);
}

int Area::GetWidth() const
{
    return bottomRight.x - topLeft.x;
}

int Area::GetHeight() const
{
    return topLeft.y - bottomRight.y;
}

Coordinate Area::GetTopLeft() const
{
    return topLeft;
}

Coordinate Area::GetBottomRight() const
{
    return bottomRight;
}

} // namespace cforge
