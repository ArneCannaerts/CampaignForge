#ifndef AREA_H
#define AREA_H

struct coordinate {
    int x = 0;
    int y = 0;
};

class Area
{
public:
    Area();

private:
    coordinate start;
    coordinate end;
};

#endif // AREA_H
