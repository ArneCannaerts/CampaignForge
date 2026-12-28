#include "mechanics/dice/diceroll.h"
#include <stdexcept>

namespace cforge
{

// Vereiste 22: at least 2 parameterized constructors
// Een worp zoals 2d6+3 bestaat enkel met een aantal, een dobbelsteen en een bonus. De constructor
// weigert minder dan 1 dobbelsteen.
// Vereiste 25: member initialization in constructors (the stuff behind a colon)
// count, die en bonus worden rechtstreeks in de initializer list opgebouwd. DiceRoll heeft geen
// default constructor, dus zo wordt elk lid in een keer met de juiste waarde gemaakt.
DiceRoll::DiceRoll(int count, DiceTypes die, int bonus)
    : count{count},
      die{die},
      bonus{bonus}
{
    if (count < 1)
    {
        throw std::invalid_argument("A dice roll needs at least one die");
    }
}

int DiceRoll::Roll() const
{
    return Dice::RollDice(count, die) + bonus;
}

int DiceRoll::Min() const
{
    return count + bonus;
}

int DiceRoll::Max() const
{
    return count * static_cast<int>(die) + bonus;
}

int DiceRoll::GetCount() const
{
    return count;
}

DiceTypes DiceRoll::GetDie() const
{
    return die;
}

int DiceRoll::GetBonus() const
{
    return bonus;
}

DiceRoll operator*(int factor, const DiceRoll& roll)
{
    return DiceRoll{factor * roll.count, roll.die, roll.bonus};
}

// Vereiste 44: useful string class usage (c++ functionality)
// De notatie van een worp ("2d6+1") wordt met std::string en std::to_string opgebouwd. Ze
// verschijnt zo in wapenbeschrijvingen en in het spel.
std::string DiceRoll::ToString() const
{
    std::string text = std::to_string(count) + "d" + std::to_string(static_cast<int>(die));

    if (bonus > 0)
    {
        text += "+" + std::to_string(bonus);
    }
    else if (bonus < 0)
    {
        text += std::to_string(bonus);   // to_string already adds the minus sign
    }
    return text;
}

} // namespace cforge
