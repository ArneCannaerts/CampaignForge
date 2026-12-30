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

    // false for a character that was made outside a campaign: the first campaign it joins decides how
    bool HasStats() const;
    void SetHasStats(bool chosen);

    // Stat points from new levels that the player hasn't spent yet
    int GetStatPoints() const;
    void SetStatPoints(int points);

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
    bool hasStats = true;
    int statPoints = 0;
};

} // namespace cforge

#endif // PLAYERCHARACTER_H
