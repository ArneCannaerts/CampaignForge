#ifndef PLAYERCHARACTER_H
#define PLAYERCHARACTER_H

#include <QObject>
#include "character/character.h"

class PlayerCharacter : public Character
{
    Q_OBJECT

public:
    explicit PlayerCharacter(QObject *parent = nullptr);
};

#endif // PLAYERCHARACTER_H
