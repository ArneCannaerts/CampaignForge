#ifndef PLAYERCHARACTER_H
#define PLAYERCHARACTER_H

#include <QObject>
#include <string>
#include "character/character.h"

class PlayerCharacter : public Character
{
    Q_OBJECT

public:
    explicit PlayerCharacter(QObject *parent = nullptr);

    //backstory
    const std::string& GetBackstory() const;
    void SetBackstory(const std::string& b);

    bool HasInspiration() const;
    void SetInspiration(bool i);

    bool IsLocked() const;
    void Lock();

    bool IsComplete() const override;

private:
    std::string backstory = "";
    bool inspiration = false;
    bool locked = false;
};

#endif // PLAYERCHARACTER_H
