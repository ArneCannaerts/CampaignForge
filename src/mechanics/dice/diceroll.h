#ifndef DICEROLL_H
#define DICEROLL_H

#include <string>
#include "mechanics/dice/dice.h"

namespace cforge
{

// A dice expression like "2d6+1": roll `count` dice of type `die`, add `bonus`.
// Value class: small, copyable, never changes after construction.
// Vereiste 15: separate header files
// Elke klasse heeft een eigen header (.h) met de declaratie en een .cpp met de implementatie. Wie
// DiceRoll gebruikt, hoeft enkel diceroll.h in te sluiten.
class DiceRoll
{
public:
    // Vereiste 30: default values in function definition
    // bonus is standaard 0, omdat de meeste worpen geen bonus hebben: DiceRoll{1, DiceTypes::D6}
    // volstaat voor 1d6.
    DiceRoll(int count, DiceTypes die, int bonus = 0);

    int Roll() const;   // random result, e.g. 2d6+1 -> 3..13
    int Min() const;    // every die shows 1
    int Max() const;    // every die shows its highest face

    int GetCount() const;
    DiceTypes GetDie() const;
    int GetBonus() const;

    std::string ToString() const;   // "2d6+1", "1d20", "1d4-1"

    // Vereiste 35: useful friend function or class
    // "2 * roll" gooit dubbel zoveel dobbelstenen met dezelfde bonus, zoals bij een critical hit.
    // Dit kan geen memberfunctie zijn, want links staat een int en niet een DiceRoll. Als friend
    // mag de operator rechtstreeks aan de private leden.
    friend DiceRoll operator*(int factor, const DiceRoll& roll);

private:
    int count;
    DiceTypes die;
    int bonus;
};

} // namespace cforge

#endif // DICEROLL_H
