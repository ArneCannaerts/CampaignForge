#ifndef ENEMY_H
#define ENEMY_H

#include <QObject>
#include "character/character.h"

class Enemy : public Character
{
    Q_OBJECT

public:
    explicit Enemy(QObject *parent = nullptr);
};

#endif // ENEMY_H
