#ifndef AREA_H
#define AREA_H

struct Coordinate {
    int x = 0;
    int y = 0;
};

class Area
{
public:
    Area(Coordinate topLeft, Coordinate bottomRight);

    bool Contains(Coordinate c) const;

    int GetWidth() const;
    int GetHeight() const;
    Coordinate GetTopLeft() const;
    Coordinate GetBottomRight() const;

private:
    Coordinate topLeft;
    Coordinate bottomRight;
};

#endif // AREA_H
