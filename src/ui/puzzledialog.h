#ifndef PUZZLEDIALOG_H
#define PUZZLEDIALOG_H

#include <vector>

class QWidget;

namespace cforge
{

class PlayerCharacter;
class Puzzle;
class Ruleset;

struct PuzzleResult
{
    bool isSolved = false;
    int mistakes = 0;   // wrong answers before that
};

// Shows the puzzle until it is solved or the players leave it. Each of the characters can look closer
// once, to find the hint.
PuzzleResult PlayPuzzle(QWidget* parent, const Puzzle& puzzle, const std::vector<PlayerCharacter*>& characters, const Ruleset& rules);

} // namespace cforge

#endif // PUZZLEDIALOG_H
