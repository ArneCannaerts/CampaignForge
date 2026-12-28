#ifndef DICE_H
#define DICE_H

namespace cforge
{

// Vereiste 37: 2 useful unsigned chars or other better usage of memory efficient type
// De hoogste dobbelsteen is 100, dus de enum past in een byte in plaats van in een int.
enum class DiceTypes : unsigned char
{
    D4 = 4,
    D6 = 6,
    D8 = 8,
    D10 = 10,
    D12 = 12,
    D20 = 20,
    D100 = 100
};

class Dice
{
public:
    static int RollDice(DiceTypes type);
    static int RollDice(int amount, DiceTypes type);
};

} // namespace cforge

#endif // DICE_H
