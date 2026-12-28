#include "world/puzzle.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace cforge
{

Puzzle::Puzzle(PuzzleKind kind)
    : kind(kind)
{
}

PuzzleKind Puzzle::GetKind() const
{
    return kind;
}

void Puzzle::SetStory(const std::string& text)
{
    story = text;
}

const std::string& Puzzle::GetStory() const
{
    return story;
}

void Puzzle::SetHint(const std::string& text)
{
    hint = text;
}

const std::string& Puzzle::GetHint() const
{
    return hint;
}

void Puzzle::SetAnswers(const std::vector<std::string>& a)
{
    answers = a;
}

const std::vector<std::string>& Puzzle::GetAnswers() const
{
    return answers;
}

void Puzzle::SetPieces(const std::vector<std::string>& p)
{
    pieces = p;
}

const std::vector<std::string>& Puzzle::GetPieces() const
{
    return pieces;
}

void Puzzle::SetSize(int s)
{
    if (s < 2 || s > 6)
        throw std::invalid_argument("A puzzle has 2 to 6 lights or tiles on each side");
    size = s;
}

int Puzzle::GetSize() const
{
    return size;
}

void Puzzle::SetPicture(const std::string& p)
{
    picture = p;
}

const std::string& Puzzle::GetPicture() const
{
    return picture;
}

void Puzzle::Check() const
{
    if (kind == PuzzleKind::MOSAIC && picture.empty())
        throw std::invalid_argument("A mosaic needs a picture");
    if (kind == PuzzleKind::LIGHTS || kind == PuzzleKind::MOSAIC)
        return;
    if (answers.empty())
        throw std::invalid_argument("A puzzle needs an answer");
    if (kind == PuzzleKind::RIDDLE)
        return;
    for (const std::string& answer : answers)
    {
        if (std::find(pieces.begin(), pieces.end(), answer) == pieces.end())
            throw std::invalid_argument("The answer \"" + answer + "\" is not one of the pieces");
    }
}

// "  The Moon! " becomes "moon", because everybody types it in another way
static std::string Simplify(const std::string& text)
{
    std::string words;
    for (const char c : text)
    {
        const unsigned char letter = static_cast<unsigned char>(c);
        if (std::isspace(letter))
            words += ' ';
        else if (!std::ispunct(letter))
            words += static_cast<char>(std::tolower(letter));
    }
    words.erase(0, std::min(words.find_first_not_of(' '), words.size()));
    words.erase(words.find_last_not_of(' ') + 1);
    for (const std::string article : {"the ", "an ", "a "})
    {
        if (words.rfind(article, 0) == 0)
            return words.substr(article.size());
    }
    return words;
}

bool Puzzle::IsRight(const std::vector<std::string>& answer) const
{
    if (kind != PuzzleKind::RIDDLE)
        return answer == answers;
    return !answer.empty() && std::any_of(answers.begin(), answers.end(), [&answer](const std::string& right)
    {
        return Simplify(right) == Simplify(answer.front());
    });
}

bool Puzzle::IsSolved() const
{
    return solved;
}

void Puzzle::SetSolved(bool s)
{
    solved = s;
}

} // namespace cforge
