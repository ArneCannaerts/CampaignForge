#ifndef EFFECT_H
#define EFFECT_H
#include <string>


//forward declarations
class Character;
class Ruleset;

class Effect
{

protected:

    Effect() = default;

public:

    virtual ~Effect() = default;

    virtual void Apply(Character& target, const Ruleset& rules) const = 0;

    virtual std::string Describe() const = 0;
};

#endif // EFFECT_H
