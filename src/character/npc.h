#ifndef NPC_H
#define NPC_H

#include <QObject>
#include "character/character.h"

class NPC : public Character
{
    Q_OBJECT

public:
    explicit NPC(QObject *parent = nullptr);
};

#endif // NPC_H
