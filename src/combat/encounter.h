#ifndef ENCOUNTER_H
#define ENCOUNTER_H

#include <cstddef>
#include <string>
#include <vector>

#include "attackresult.h"

class Character;
class Weapon;
class Ruleset;

// A fight between characters, turn by turn. Typical use: AddParticipant() for everyone, Start(),
// then Attack() and NextTurn() until IsFinished(), and finally DistributeXp().
//
// Vereiste 6: useful and correct object composition (explain why)
// Aggregation (refers to, does NOT own): een Encounter bewaart enkel pointers naar de characters
// en naar de ruleset. De Campaign blijft eigenaar. Een Encounter is tijdelijk (hij wordt niet
// bewaard) en mag dus nooit langer leven dan de characters die eraan deelnemen.
class Encounter
{
public:
    explicit Encounter(const Ruleset& rules);

    // Before Start() only. A participant can't be added twice.
    void AddParticipant(Character& character);

    // Rolls initiative for everyone (highest first) and starts round 1 with the first living
    // participant. Needs at least two participants.
    void Start();

    // Turn order
    Character& CurrentActor() const;
    void NextTurn();   // skips dead participants; a new round starts when the order wraps around
    int GetRound() const;
    const std::vector<Character*>& GetTurnOrder() const;

    // The current actor attacks the target with a weapon that is equipped. Rolls d20 plus the
    // attack bonus against the target's armor class, then rolls damage on a hit.
    AttackResult Attack(Character& attacker, Character& target, const Weapon& weapon);

    // The whole attack of the current actor: once with every equipped weapon, or with bare fists
    // without a weapon. Returns what happened, ready to show.
    std::string AttackWithAllWeapons(Character& target);

    // Somebody alive that the current actor is hostile to, picked at random (nullptr if nobody)
    Character* PickTarget() const;

    // True when nobody alive is hostile to anybody else who is alive.
    bool IsFinished() const;

    // Once the encounter is finished: the XP of every dead enemy is split evenly over the living
    // player characters. Returns the XP each of them got (0 when nobody got any or it was
    // already handed out).
    int DistributeXp();

private:
    bool IsParticipant(const Character& character) const;
    AttackResult RollAttack(const Character& attacker, Character& target, const Weapon& weapon) const;
    void MoveToLivingParticipant();   // from currentTurn on, wrapping and counting rounds

    const Ruleset* rules;                  // observes, never null
    std::vector<Character*> participants;  // in the order they were added
    std::vector<Character*> turnOrder;     // by initiative, filled by Start()
    std::size_t currentTurn = 0;
    int round = 1;
    bool started = false;
    bool xpDistributed = false;
};

#endif // ENCOUNTER_H
