#include "encounter.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "character/character.h"
#include "inventory/weapon.h"
#include "mechanics/check.h"
#include "mechanics/dice/dice.h"
#include "mechanics/ruleset/ruleset.h"

namespace cforge
{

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

    // The first in the order may be dead or surprised; the round only counts up when we wrap around
    MoveToNextFighter();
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
    MoveToNextFighter();
}

void Encounter::SurpriseSide(bool players)
{
    (players ? playersSurprised : opponentsSurprised) = true;
}

bool Encounter::CanTakeTurn(const Character& c) const
{
    if (round == 1 && (c.EarnsXp() ? playersSurprised : opponentsSurprised))
        return false;
    return c.IsAlive() || IsDying(c);
}

void Encounter::MoveToNextFighter()
{
    // At most two full laps: in the first one everybody can be surprised
    for (std::size_t i = 0; i < 2 * turnOrder.size(); ++i)
    {
        if (currentTurn >= turnOrder.size())
        {
            currentTurn = 0;
            ++round;
        }

        if (CanTakeTurn(*turnOrder[currentTurn]))
        {
            StartTurn();
            return;
        }

        ++currentTurn;
    }

    // Everybody is dead: stay put, IsFinished() is true now
    currentTurn = 0;
}

void Encounter::StartTurn()
{
    actions = 1;
    bonusAction = true;
    for (Condition c : {Condition::DODGING, Condition::SHIELDED, Condition::RECKLESS})
        SpendCondition(CurrentActor(), c);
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

    return RollStrike(attacker, target, WeaponStrike(attacker, weapon));
}

Encounter::Strike Encounter::WeaponStrike(const Character& attacker, const Weapon& weapon) const
{
    Strike strike;
    strike.bonus = rules->AttackBonus(attacker, weapon);
    strike.damageBonus = strike.bonus - rules->ProficiencyBonus(attacker.GetLevel());   // the modifier of the stat
    strike.dice = weapon.GetDamage();
    strike.type = weapon.GetDamageType();
    strike.with = weapon.GetName().empty() ? "bare hands" : weapon.GetName();
    return strike;
}

AttackResult Encounter::RollStrike(const Character& attacker, Character& target, const Strike& strike)
{
    // Advantage and disadvantage cancel each other out
    const bool advantage = SpendCondition(attacker, Condition::ADVANTAGE) || HasCondition(attacker, Condition::RECKLESS)
                           || HasCondition(target, Condition::RECKLESS);
    const bool disadvantage = SpendCondition(attacker, Condition::DISTRACTED) || HasCondition(target, Condition::DODGING);
    const Luck luck = advantage == disadvantage ? Luck::NORMAL : advantage ? Luck::ADVANTAGE : Luck::DISADVANTAGE;

    int bonus = strike.bonus;
    if (HasCondition(attacker, Condition::BLESSED))
        bonus += Dice::RollDice(DiceTypes::D4);
    if (SpendCondition(attacker, Condition::INSPIRED))
        bonus += Dice::RollDice(DiceTypes::D6);

    // d20 + bonus against the target's armor class; the ruleset decides what hits and what is a
    // critical hit
    FightEvent event;
    event.actor = &attacker;
    event.target = &target;
    const int armorClass = rules->ArmorClass(target) + (HasCondition(target, Condition::SHIELDED) ? 5 : 0);
    event.check = RollCheck(bonus, armorClass, luck);
    event.check.success = rules->AttackHits(event.check.roll, bonus, armorClass);

    AttackResult result;
    result.hit = event.check.success;
    result.critical = result.hit && rules->IsCriticalHit(event.check.roll);

    const std::string who = NameOf(attacker) + " attacks " + NameOf(target);
    if (result.hit)
    {
        // A critical hit rolls every die twice
        int extra = 0;
        for (int i = 0; i < (result.critical ? 2 : 1); i++)
        {
            extra += i == 0 ? strike.damageBonus : -strike.dice.GetBonus();   // bonuses only count once
            extra += strike.dice.Roll();
            if (strike.extra != nullptr)
                extra += strike.extra->dice.Roll();
            if (HasCondition(attacker, Condition::MARKING))
                extra += Dice::RollDice(DiceTypes::D6);
        }
        if (HasCondition(attacker, Condition::RAGING) && IsPhysical(strike.type))
            extra += 2;
        result.damageDealt = DealDamage(target, strike.type, std::max(1, extra));
        result.description = who + (result.critical ? " with a critical hit" : " and hits") + " for "
                             + std::to_string(result.damageDealt) + " damage";
        if (!target.IsAlive())
            result.description += target.EarnsXp() ? " and " + NameOf(target) + " goes down"
                                                   : " and " + NameOf(target) + " is defeated";
    }
    else
        result.description = who + " and misses";

    event.critical = result.critical;
    event.damage = result.damageDealt;
    event.text = result.description + " (" + strike.with + ")";
    AddEvent(event);
    return result;
}

int Encounter::DealDamage(Character& target, DamageTypes type, int amount)
{
    if (HasCondition(target, Condition::RAGING) && IsPhysical(type))
        amount = std::max(1, amount / 2);

    const int healthBefore = target.GetHealth();
    target.TakeDamage({type, amount});   // armor resistance and immunities are applied in there
    if (!target.IsAlive())
        conditions[&target].clear();
    return healthBefore - target.GetHealth();
}

void Encounter::StrikeWithWeapons(Character& target, const Ability* extra)
{
    // Vereiste 38: at least 4 useful const references for variables
    // attacker is het character dat aan de beurt is. Een const referentie vermijdt een kopie (een
    // Character kan niet eens gekopieerd worden) en het kan hier niet gewijzigd worden.
    const Character& attacker = CurrentActor();
    const std::vector<ItemID> weapons = attacker.GetLoadout().GetWeapons();
    std::vector<Strike> strikes;
    for (ItemID id : weapons)
    {
        // The loadout only calls weapons "weapons", so the static_cast is safe
        strikes.push_back(WeaponStrike(attacker, static_cast<const Weapon&>(*attacker.GetInventory().GetItem(id))));
    }
    if (strikes.empty())
        strikes.push_back(WeaponStrike(attacker, Weapon(0)));   // a new Weapon does 1d4 bludgeoning damage

    for (Strike& strike : strikes)
    {
        if (!target.IsAlive())
            break;   // the first weapon was enough

        if (extra != nullptr)
        {
            strike.extra = extra;
            strike.with = extra->name + ", " + strike.with;
            extra = nullptr;   // only the first weapon gets the extra damage
        }
        RollStrike(attacker, target, strike);
    }
}

// ---- What a fighter can do in a turn ----

bool Encounter::HasAction() const
{
    return actions > 0;
}

bool Encounter::HasBonusAction() const
{
    return bonusAction;
}

std::vector<Ability> Encounter::GetAbilities(const Character& c) const
{
    return rules->Abilities(c.GetCharacterClass(), c.GetLevel());
}

int Encounter::UsesLeft(const Character& c, const Ability& ability) const
{
    const int max = MaxUses(ability, c.GetLevel());
    return max == 0 ? -1 : std::max(0, max - c.GetUses(ability.name));
}

std::string Encounter::WhyNot(const Ability& ability) const
{
    // Vereiste 38: at least 4 useful const references for variables
    // actor is enkel nodig om te lezen wat hij kan. Een const referentie verwijst naar het echte
    // character zonder het te kopieren of te wijzigen.
    const Character& actor = CurrentActor();
    if (!actor.IsAlive())
        return "You are down.";
    if (UsesLeft(actor, ability) == 0)
        return "Rest first, then you can use this again.";
    if (ability.isBonus ? !HasBonusAction() : !HasAction())
        return ability.isBonus ? "You already used your bonus action." : "You already used your action.";
    if (ability.name == "Sneak Attack" && !HasCondition(actor, Condition::ADVANTAGE))
    {
        const std::vector<Character*> allies = GetAllies(actor);
        if (std::none_of(allies.begin(), allies.end(),
                         [&actor](const Character* c) { return c != &actor && c->IsAlive(); }))
            return "This needs advantage, or a friend who keeps the target busy.";
    }
    return "";
}

void Encounter::AttackWithWeapons(Character& target)
{
    SpendAction();
    StrikeWithWeapons(target, nullptr);
}

void Encounter::SpendAction()
{
    if (!HasAction())
        throw std::logic_error("There is no action left in this turn");
    --actions;
}

void Encounter::Dodge()
{
    SpendAction();
    AddCondition(CurrentActor(), Condition::DODGING);
    FightEvent event;
    event.actor = &CurrentActor();
    event.text = NameOf(CurrentActor()) + " dodges: attacks have disadvantage until the next turn";
    AddEvent(event);
}

void Encounter::UseAbility(const Ability& ability, Character* chosen)
{
    const std::string problem = WhyNot(ability);
    if (!problem.empty())
        throw std::logic_error(problem);

    Character& actor = CurrentActor();
    std::vector<Character*> targets;
    switch (ability.target)
    {
    case AbilityTarget::SELF: targets = {&actor}; break;
    case AbilityTarget::ALLIES: targets = GetAllies(actor); break;
    case AbilityTarget::ALL_ENEMIES: targets = GetOpponents(actor); break;
    case AbilityTarget::ENEMY:
    case AbilityTarget::ALLY:
        if (chosen == nullptr)
            throw std::invalid_argument("Choose a target first");
        targets = {chosen};
        break;
    }

    if (ability.isBonus)
        bonusAction = false;
    else
        SpendAction();
    if (ability.uses > 0)
        actor.SetUses(ability.name, actor.GetUses(ability.name) + 1);

    const int modifier = rules->StatModifier(actor.GetStat(ability.stat));
    const int proficiency = rules->ProficiencyBonus(actor.GetLevel());
    FightEvent event;
    event.actor = &actor;

    switch (ability.kind)
    {
    case AbilityKind::WEAPON:
        if (ability.condition != Condition::NONE)
            AddCondition(actor, ability.condition);
        StrikeWithWeapons(*targets.front(), &ability);
        return;

    case AbilityKind::SPELL_ATTACK:
    {
        Strike strike;
        strike.bonus = modifier + proficiency;
        strike.dice = ability.dice;
        strike.type = ability.damageType;
        strike.with = ability.name;
        for (int i = 0; i < ability.hits && targets.front()->IsAlive(); i++)
            RollStrike(actor, *targets.front(), strike);
        return;
    }

    case AbilityKind::SAVE:
    case AbilityKind::ALWAYS_HITS:
        // Everybody gets the same damage roll, but resists alone
        event.damage = ability.dice.Roll();
        for (Character* target : targets)
        {
            FightEvent one = event;
            one.target = target;
            if (ability.kind == AbilityKind::SAVE)
            {
                one.check = RollCheck(rules->StatModifier(target->GetStat(ability.saveStat)), 8 + proficiency + modifier);
                if (one.check.success)
                    one.damage /= 2;
                else if (ability.condition != Condition::NONE)
                    AddCondition(*target, ability.condition);
            }
            const bool resisted = ability.kind == AbilityKind::SAVE && one.check.success;
            if (one.damage > 0)
                one.damage = DealDamage(*target, ability.damageType, one.damage);
            one.text = NameOf(actor) + " uses " + ability.name + ": " + NameOf(*target)
                       + (resisted ? " resists and takes " : " takes ") + std::to_string(one.damage) + " damage"
                       + (target->IsAlive() ? "" : target->EarnsXp() ? " and goes down" : " and is defeated");
            AddEvent(one);
        }
        return;

    case AbilityKind::HEAL:
        for (Character* target : targets)
        {
            const int before = target->GetHealth();
            target->Heal(std::max(1, ability.dice.Roll() + std::max(0, modifier)));
            deathSaves.erase(target);
            event.target = target;
            event.healing = target->GetHealth() - before;
            event.text = NameOf(actor) + " uses " + ability.name + ": " + NameOf(*target)
                         + (before == 0 ? " is back up with " : " heals ") + std::to_string(event.healing) + " health";
            AddEvent(event);
        }
        return;

    case AbilityKind::EXTRA_ACTION:
        ++actions;
        break;

    case AbilityKind::CONDITION:
        for (const Character* target : targets)
            AddCondition(*target, ability.condition);
        if (ability.target == AbilityTarget::ALLY)
            event.target = targets.front();
        break;
    }
    event.text = NameOf(actor) + " uses " + ability.name
                 + (event.target != nullptr && event.target != &actor ? " on " + NameOf(*event.target) : "");
    AddEvent(event);
}

// ---- Conditions ----

bool Encounter::IsPhysical(DamageTypes type) const
{
    return type == DamageTypes::BLUDGEONING || type == DamageTypes::PIERCING || type == DamageTypes::SLASHING;
}

void Encounter::AddCondition(const Character& c, Condition condition)
{
    conditions[&c].insert(condition);
}

const std::set<Condition>& Encounter::GetConditions(const Character& c) const
{
    static const std::set<Condition> NOTHING;
    const auto it = conditions.find(&c);
    return it == conditions.end() ? NOTHING : it->second;
}

bool Encounter::HasCondition(const Character& c, Condition condition) const
{
    return GetConditions(c).count(condition) > 0;
}

bool Encounter::SpendCondition(const Character& c, Condition condition)
{
    return conditions[&c].erase(condition) > 0;
}

// ---- Down but not out ----

int Encounter::GetDeathSaves(const Character& c, bool successes) const
{
    const auto it = deathSaves.find(&c);
    if (it == deathSaves.end())
        return 0;
    return successes ? it->second.first : it->second.second;
}

bool Encounter::IsDying(const Character& c) const
{
    return c.EarnsXp() && !c.IsAlive() && GetDeathSaves(c, true) < 3 && !IsOut(c);
}

bool Encounter::IsOut(const Character& c) const
{
    return !c.IsAlive() && GetDeathSaves(c, false) >= 3;
}

void Encounter::RollDeathSave()
{
    Character& actor = CurrentActor();
    if (!IsDying(actor))
        throw std::logic_error("This character doesn't need a death save");

    FightEvent event;
    event.actor = &actor;
    event.check = RollCheck(0, 10);
    std::pair<int, int>& saves = deathSaves[&actor];
    event.text = NameOf(actor) + " fights for their life";
    if (event.check.roll == 20)   // 5e: straight back on your feet
    {
        actor.Heal(1);
        event.target = &actor;
        event.healing = 1;
        event.text += " and gets back up!";
        deathSaves.erase(&actor);
    }
    else if (event.check.success)
    {
        ++saves.first;
        event.text += saves.first == 3 ? " and is stable now" : ": success " + std::to_string(saves.first) + " of 3";
    }
    else
    {
        saves.second = std::min(3, saves.second + (event.check.roll == 1 ? 2 : 1));   // 5e: a 1 counts twice
        event.text += saves.second == 3 ? " but is out for the rest of this fight"
                                        : ": failure " + std::to_string(saves.second) + " of 3";
    }
    AddEvent(event);
}

// ---- The opponents ----

std::vector<Character*> Encounter::GetOpponents(const Character& c) const
{
    std::vector<Character*> result;
    for (Character* other : participants)
    {
        // Players aren't hostile by themselves, so there it counts who wants to fight them
        if (other != &c && other->IsAlive() && (c.EarnsXp() ? other->IsHostileTo(c) : c.IsHostileTo(*other)))
            result.push_back(other);
    }
    return result;
}

std::vector<Character*> Encounter::GetAllies(const Character& c) const
{
    std::vector<Character*> result;
    for (Character* other : participants)
    {
        const bool canHelp = other->IsAlive() || (other->EarnsXp() && !IsOut(*other));   // or can be helped
        if (canHelp && other->EarnsXp() == c.EarnsXp() && other->IsEnemy() == c.IsEnemy())
            result.push_back(other);
    }
    return result;
}

void Encounter::PlayOpponentTurn()
{
    Character& actor = CurrentActor();

    // Everybody with challenge rating 1 or more knows the abilities of their class
    if (actor.GetXpReward(*rules) >= rules->XpForChallenge(1))
    {
        for (const bool bonus : {true, false})
        {
            for (const Ability& ability : GetAbilities(actor))
            {
                if (ability.isBonus != bonus || !WhyNot(ability).empty() || Dice::RollDice(DiceTypes::D6) > 3)
                    continue;

                Character* target = PickTarget();
                if (ability.kind == AbilityKind::HEAL)
                {
                    target = &actor;
                    for (Character* ally : GetAllies(actor))
                    {
                        if (ally->GetHealth() < target->GetHealth())
                            target = ally;
                    }
                    if (target->GetHealth() * 2 > target->GetMaxHealth())
                        continue;   // nobody needs it yet
                }
                else if (ability.target == AbilityTarget::ALLY)
                    target = &actor;
                if (target != nullptr)
                    UseAbility(ability, target);
            }
        }
    }

    Character* target = PickTarget();
    if (target != nullptr && HasAction())
        AttackWithWeapons(*target);
}

// ---- What happened ----

void Encounter::AddEvent(FightEvent event)
{
    if (event.target != nullptr)
        event.healthAfter = event.target->GetHealth();
    events.push_back(event);
}

std::vector<FightEvent> Encounter::TakeEvents()
{
    std::vector<FightEvent> result;
    result.swap(events);
    return result;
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

} // namespace cforge
