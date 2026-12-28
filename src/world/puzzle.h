#ifndef PUZZLE_H
#define PUZZLE_H

#include <string>
#include <vector>

namespace cforge
{

enum class PuzzleKind
{
    RIDDLE,    // type the answer
    ORDER,     // press the pieces in the right order
    LOCK,      // every ring of the lock has all the pieces on it, turn each ring to the right one
    LIGHTS,    // touching a light also switches the lights next to it, all of them have to burn
    MOSAIC     // a picture in tiles that lie in the wrong place, swap them
};

inline std::string ToString(PuzzleKind value)
{
    switch (value)
    {
    case PuzzleKind::RIDDLE: return "Riddle";
    case PuzzleKind::ORDER: return "Right order";
    case PuzzleKind::LOCK: return "Lock with symbols";
    case PuzzleKind::LIGHTS: return "Lights";
    case PuzzleKind::MOSAIC: return "Broken mosaic";
    }
    return "Unknown";
}

// Something in a place that the players have to solve together. Solving it can reveal hidden places, see
// POI::HideUntilPuzzle. Which of the fields count depends on the kind.
class Puzzle
{
public:
    explicit Puzzle(PuzzleKind kind);

    PuzzleKind GetKind() const;

    void SetStory(const std::string& text);   // what the players see
    const std::string& GetStory() const;
    void SetHint(const std::string& text);    // for who looks closely, may be empty
    const std::string& GetHint() const;

    // Riddle: every answer that is right. Order and lock: the right pieces, from first to last.
    void SetAnswers(const std::vector<std::string>& answers);
    const std::vector<std::string>& GetAnswers() const;
    // Order and lock: everything that can be chosen
    void SetPieces(const std::vector<std::string>& pieces);
    const std::vector<std::string>& GetPieces() const;
    // Lights and mosaic: this many on each side
    void SetSize(int size);   // 2 to 6
    int GetSize() const;
    // Mosaic: the picture, see POI::SetMapImage
    void SetPicture(const std::string& picture);
    const std::string& GetPicture() const;

    // Throws std::invalid_argument if nobody could ever solve it, for example without an answer
    void Check() const;

    // For a riddle, an order and a lock. Capitals, spaces around it and "the" or "a" don't matter in a riddle.
    bool IsRight(const std::vector<std::string>& answer) const;

    bool IsSolved() const;
    void SetSolved(bool solved);

private:
    PuzzleKind kind;
    std::string story;
    std::string hint;
    std::vector<std::string> answers;
    std::vector<std::string> pieces;
    int size = 3;
    std::string picture;
    bool solved = false;
};

} // namespace cforge

#endif // PUZZLE_H
