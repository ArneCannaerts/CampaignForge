#ifndef ENCOUNTER_H
#define ENCOUNTER_H

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "ability.h"
#include "attackresult.h"

namespace cforge
{

class Character;
class Weapon;
class Ruleset;

// A fight between characters, turn by turn. Typical use: AddParticipant() for everyone, Start(),
// then the players' actions, PlayOpponentTurn() and NextTurn() until IsFinished(), and finally
// DistributeXp().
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

    // Before Start() too: one side was caught off guard and does nothing in the first round
    void SurpriseSide(bool players);

    // Rolls initiative for everyone (highest first) and starts round 1 with the first living
    // participant. Needs at least two participants.
    void Start();

    // Turn order
    Character& CurrentActor() const;
    void NextTurn();   // skips who can't do anything; a new round starts when the order wraps around
    int GetRound() const;
    const std::vector<Character*>& GetTurnOrder() const;

    // The current actor attacks the target with a weapon that is equipped. Rolls d20 plus the
    // attack bonus against the target's armor class, then rolls damage on a hit: the dice of the
    // weapon plus the modifier of the stat.
    AttackResult Attack(Character& attacker, Character& target, const Weapon& weapon);

    // What the current actor can do this turn: one action and one bonus action
    bool HasAction() const;
    bool HasBonusAction() const;
    std::vector<Ability> GetAbilities(const Character& character) const;
    int UsesLeft(const Character& character, const Ability& ability) const;   // -1 = no limit
    std::string WhyNot(const Ability& ability) const;   // why the current actor can't use it now, empty = it's fine
    void UseAbility(const Ability& ability, Character* target);   // the target only for ENEMY and ALLY
    void AttackWithWeapons(Character& target);   // the normal attack, as an action
    void Dodge();                                // an action too
    void SpendAction();                          // for something the encounter doesn't know, such as a potion
    void AddCondition(const Character& character, Condition condition);
    const std::set<Condition>& GetConditions(const Character& character) const;

    // A player with 0 health is down but not out. Every turn they roll a d20: 10 or more is a success.
    // With 3 successes they are stable, with 3 failures they are out for the rest of the fight.
    // Healing gets them back up, unless they are out.
    bool IsDying(const Character& character) const;
    bool IsOut(const Character& character) const;
    int GetDeathSaves(const Character& character, bool successes) const;
    void RollDeathSave();

    // Chooses and does everything for an opponent. The strong ones also use the abilities of their class.
    void PlayOpponentTurn();

    // Everything that happened since the last time this was asked
    std::vector<FightEvent> TakeEvents();

    std::vector<Character*> GetOpponents(const Character& character) const;   // the living ones
    std::vector<Character*> GetAllies(const Character& character) const;      // with the character, and who is dying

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
    // Everything that makes one attack different from another
    struct Strike
    {
        int bonus = 0;         // on the attack roll
        int damageBonus = 0;
        DiceRoll dice{1, DiceTypes::D4};
        DamageTypes type = DamageTypes::BLUDGEONING;
        const Ability* extra = nullptr;   // adds the dice of this ability
        std::string with;      // the name of the weapon or spell
    };
    Strike WeaponStrike(const Character& attacker, const Weapon& weapon) const;
    AttackResult RollStrike(const Character& attacker, Character& target, const Strike& strike);
    void StrikeWithWeapons(Character& target, const Ability* extra);   // once with every weapon in hand, or bare hands
    int DealDamage(Character& target, DamageTypes type, int amount);   // what was really lost
    void AddEvent(FightEvent event);
    bool IsPhysical(DamageTypes type) const;
    bool HasCondition(const Character& character, Condition condition) const;
    bool SpendCondition(const Character& character, Condition condition);   // false if it wasn't there
    bool CanTakeTurn(const Character& character) const;
    void StartTurn();
    void MoveToNextFighter();   // from currentTurn on, wrapping and counting rounds

    const Ruleset* rules;                  // observes, never null
    std::vector<Character*> participants;  // in the order they were added
    std::vector<Character*> turnOrder;     // by initiative, filled by Start()
    std::size_t currentTurn = 0;
    int round = 1;
    std::map<const Character*, std::set<Condition>> conditions;
    std::map<const Character*, std::pair<int, int>> deathSaves;   // successes and failures
    std::vector<FightEvent> events;
    int actions = 1;            // left in this turn
    bool bonusAction = true;
    bool playersSurprised = false;
    bool opponentsSurprised = false;
    bool started = false;
    bool xpDistributed = false;
};

} // namespace cforge

#endif // ENCOUNTER_H
