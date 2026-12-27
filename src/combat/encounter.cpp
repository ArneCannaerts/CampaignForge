#include "encounter.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "character/character.h"
#include "inventory/weapon.h"
#include "mechanics/dice/dice.h"
#include "mechanics/ruleset/ruleset.h"

namespace
{
// Characters have no public name accessor, only GetInfo().
const std::string& NameOf(const Character& c)
{
    return c.GetInfo().name;
}
}

Encounter::Encounter(const Ruleset& rules)
    : rules{&rules}
{
}

void Encounter::AddParticipant(Character& character)
{
    if (started)
        throw std::logic_error("Participants can't be added once the encounter has started");

    if (IsParticipant(character))
        throw std::invalid_argument("This character already takes part in the encounter");

    participants.push_back(&character);
}

bool Encounter::IsParticipant(const Character& character) const
{
    return std::find(participants.begin(), participants.end(), &character) != participants.end();
}

void Encounter::Start()
{
    if (started)
        throw std::logic_error("The encounter has already started");

    if (participants.size() < 2)
        throw std::logic_error("An encounter needs at least two participants");

    const bool anyoneAlive = std::any_of(participants.begin(), participants.end(),
                                         [](const Character* c) { return c->IsAlive(); });
    if (!anyoneAlive)
        throw std::logic_error("Nobody in this encounter is alive");

    std::vector<std::pair<int, Character*>> rolls;
    for (Character* c : participants)
        rolls.emplace_back(rules->RollInitiative(*c), c);

    // Highest initiative first; a tie keeps the order in which they were added
    std::stable_sort(rolls.begin(), rolls.end(),
                     [](const auto& a, const auto& b) { return a.first > b.first; });

    turnOrder.clear();
    for (const auto& roll : rolls)
        turnOrder.push_back(roll.second);

    started = true;
    round = 1;
    currentTurn = 0;

    // The first in the order may be dead already; the round only counts up when we wrap around
    if (!turnOrder[currentTurn]->IsAlive())
        MoveToLivingParticipant();
}

Character& Encounter::CurrentActor() const
{
    if (!started)
        throw std::logic_error("The encounter has not started");

    return *turnOrder[currentTurn];
}

void Encounter::NextTurn()
{
    if (!started)
        throw std::logic_error("The encounter has not started");

    ++currentTurn;
    MoveToLivingParticipant();
}

void Encounter::MoveToLivingParticipant()
{
    // At most one full lap: Start() made sure somebody is alive, and nobody comes back to life
    for (std::size_t i = 0; i < turnOrder.size(); ++i)
    {
        if (currentTurn >= turnOrder.size())
        {
            currentTurn = 0;
            ++round;
        }

        if (turnOrder[currentTurn]->IsAlive())
            return;

        ++currentTurn;
    }

    // Everybody is dead: stay put, IsFinished() is true now
    currentTurn = 0;
}

int Encounter::GetRound() const
{
    return round;
}

const std::vector<Character*>& Encounter::GetTurnOrder() const
{
    return turnOrder;
}

AttackResult Encounter::Attack(Character& attacker, Character& target, const Weapon& weapon)
{
    if (!started)
        throw std::logic_error("The encounter has not started");

    if (&attacker != &CurrentActor())
        throw std::logic_error("It is not this character's turn");

    if (!IsParticipant(target))
        throw std::invalid_argument("The target does not take part in the encounter");

    if (&attacker == &target)
        throw std::invalid_argument("A character can't attack itself");

    if (!target.IsAlive())
        throw std::invalid_argument("The target is already dead");

    if (!attacker.GetLoadout().IsEquipped(weapon.GetID()))
        throw std::invalid_argument("The attacker does not have this weapon equipped");

    return RollAttack(attacker, target, weapon);
}

AttackResult Encounter::RollAttack(const Character& attacker, Character& target, const Weapon& weapon) const
{
    AttackResult result;

    // d20 + attack bonus against the target's armor class; the ruleset decides what hits and what
    // is a critical hit
    const int naturalRoll = Dice::RollDice(DiceTypes::D20);
    const int attackBonus = rules->AttackBonus(attacker, weapon);
    const int armorClass = rules->ArmorClass(target);

    result.critical = rules->IsCriticalHit(naturalRoll);
    result.hit = rules->AttackHits(naturalRoll, attackBonus, armorClass);

    const std::string who = NameOf(attacker) + " attacks " + NameOf(target);

    if (!result.hit)
    {
        result.critical = false;
        result.description = who + " and misses";
        return result;
    }

    // The weapon rolls its own damage and type. A roll of 0 or less (e.g. 1d4-3) does nothing:
    // TakeDamage only accepts damage of at least 1.
    const DamageInstance damage = weapon.RollDamage(result.critical);

    if (damage.amount >= 1)
    {
        const int healthBefore = target.GetHealth();
        target.TakeDamage(damage);   // armor resistance and immunities are applied in there
        result.damageDealt = healthBefore - target.GetHealth();
    }

    result.description = who + (result.critical ? " with a critical hit" : " and hits") + " for "
                         + std::to_string(result.damageDealt) + " damage";

    if (!target.IsAlive())
        result.description += " and " + NameOf(target) + " is defeated";

    return result;
}

std::string Encounter::AttackWithAllWeapons(Character& target)
{
    Character& attacker = CurrentActor();
    const std::vector<ItemID> weapons = attacker.GetLoadout().GetWeapons();

    if (weapons.empty())
    {
        Weapon fists(0);   // a new Weapon does 1d4 bludgeoning damage
        return RollAttack(attacker, target, fists).description + " (bare hands)";
    }

    std::string text;
    for (ItemID id : weapons)
    {
        if (!target.IsAlive())
            break;   // the first weapon was enough

        // The loadout only calls weapons "weapons", so the static_cast is safe
        const Weapon& weapon = static_cast<const Weapon&>(*attacker.GetInventory().GetItem(id));
        if (!text.empty())
            text += "\n";
        text += Attack(attacker, target, weapon).description + " (" + weapon.GetName() + ")";
    }
    return text;
}

Character* Encounter::PickTarget() const
{
    const Character& actor = CurrentActor();
    std::vector<Character*> targets;
    for (Character* c : participants)
    {
        if (c != &actor && c->IsAlive() && actor.IsHostileTo(*c))
            targets.push_back(c);
    }
    if (targets.empty())
        return nullptr;

    // Dice only knows fixed sizes, so a d100 is wrapped around the list
    return targets[Dice::RollDice(DiceTypes::D100) % targets.size()];
}

bool Encounter::IsFinished() const
{
    if (!started)
        return false;

    for (const Character* a : participants)
    {
        if (!a->IsAlive())
            continue;

        for (const Character* b : participants)
        {
            if (a != b && b->IsAlive() && a->IsHostileTo(*b))
                return false;   // somebody still has someone to fight
        }
    }

    return true;
}

int Encounter::DistributeXp()
{
    if (!IsFinished())
        throw std::logic_error("The encounter is not finished yet");

    if (xpDistributed)
        return 0;

    xpDistributed = true;

    // Virtual calls decide who pays and who collects: defeated enemies are worth XP, living
    // player characters earn it. Every other character type answers 0 / false.
    int totalXp = 0;
    std::vector<Character*> receivers;

    for (Character* c : participants)
    {
        if (!c->IsAlive())
            totalXp += c->GetXpReward(*rules);
        else if (c->EarnsXp())
            receivers.push_back(c);
    }

    if (receivers.empty())
        return 0;

    const int share = totalXp / static_cast<int>(receivers.size());

    if (share > 0)
    {
        for (Character* c : receivers)
            c->GainXP(share);
    }

    return share;
}
