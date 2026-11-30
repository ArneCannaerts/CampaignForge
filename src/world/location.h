#ifndef LOCATION_H
#define LOCATION_H

struct coordinate {
    int x = 0;
    int y = 0;
};

class Location
{
public:
    Location();

private:
    coordinate start;
    coordinate end;
};

#endif // LOCATION_H
