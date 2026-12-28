#ifndef PLAYERCHARACTER_H
#define PLAYERCHARACTER_H

#include <QObject>
#include <string>
#include "character/character.h"

namespace cforge
{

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

    std::string GetSummary() const override;

    bool IsHostileTo(const Character& other) const override;   // always false, see the .cpp

    bool IsComplete() const override;
    bool EarnsXp() const override;   // always true: player characters collect the XP

private:
    std::string backstory = "";
    bool inspiration = false;
    bool locked = false;
};

} // namespace cforge

#endif // PLAYERCHARACTER_H
