#include "content/travelevents.h"

#include <algorithm>
#include <set>

#include "character/characterfactory.h"
#include "content/defaultoptions.h"
#include "mechanics/dice/dice.h"
#include "mechanics/ruleset/ruleset.h"

namespace cforge
{

using Kinds = std::set<BiomeKind>;

struct EventOption
{
    Kinds kinds;   // empty = everywhere
    TravelEvent event;
};

static const std::vector<EventOption>& EventOptions()
{
    static const std::vector<EventOption> options = {
        {{}, {"A broken cart", "A merchant sits next to a cart with a broken wheel. \"Could you lift it for me? Just for a moment!\"",
              Skill::ATHLETICS, 12, "The wheel is back on, and the merchant tells the whole world about you.", TravelResult::INSPIRATION,
              "The cart falls back in the mud, right on your toes.", TravelResult::HURT}},
        {{}, {"Strangers around a fire", "Three travellers wave at you from their campfire. Their soup smells good, but they look you up and down.",
              Skill::PERSUASION, 11, "You share stories and soup, and feel a lot better.", TravelResult::HEAL,
              "The talk goes nowhere. You walk on with an empty stomach.", TravelResult::NOTHING}},
        {{}, {"The storm", "Black clouds roll in and the first lightning strikes. You need a dry place, and quickly.",
              Skill::SURVIVAL, 12, "You find shelter just in time and even get some sleep.", TravelResult::HEAL,
              "You are soaked, cold and bruised by hail.", TravelResult::HURT}},
        {{}, {"An old gravestone", "A stone with worn letters stands next to the road. Somebody left fresh flowers.",
              Skill::INVESTIGATION, 13, "You can read it: \"They stood when others ran.\" That stays with you.", TravelResult::INSPIRATION,
              "The letters are too worn to read.", TravelResult::NOTHING}},
        {{BiomeKind::FOREST, BiomeKind::JUNGLE}, {"Lost between the trees", "Every tree looks the same, and you have seen that stump before.",
              Skill::SURVIVAL, 12, "You follow the moss and a small stream, and find berries on the way.", TravelResult::HEAL,
              "You walk in circles through thorns for hours.", TravelResult::HURT}},
        {{BiomeKind::FOREST, BiomeKind::PLAINS}, {"The hunters' trap", "Something clicks under your foot. Nobody moves.",
              Skill::STEALTH, 12, "Slowly, slowly you step away. Not today!", TravelResult::INSPIRATION,
              "The net goes up, and so do you. The way down hurts.", TravelResult::HURT}},
        {{BiomeKind::SWAMP}, {"Lights in the mist", "Small green lights dance above the water. They seem to show a way.",
              Skill::SURVIVAL, 13, "You know what they are and don't follow them. Behind you, something big sinks back into the water.",
              TravelResult::INSPIRATION, "You follow them into the deep mud, and it takes hours to get out.", TravelResult::HURT}},
        {{BiomeKind::MOUNTAINS, BiomeKind::VOLCANIC, BiomeKind::CAVES}, {"Falling rocks", "A rumble above you. Small stones first, then bigger ones.",
              Skill::ATHLETICS, 12, "You pull everybody under a ledge, just in time.", TravelResult::INSPIRATION,
              "Not everybody is fast enough.", TravelResult::HURT}},
        {{BiomeKind::DESERT}, {"The dry well", "The well on your map is dry. The sun is still climbing.",
              Skill::SURVIVAL, 13, "You dig where the ants go, and find water.", TravelResult::HEAL,
              "You go on without water, and it shows.", TravelResult::HURT}},
        {{BiomeKind::SNOW}, {"Thin ice", "Halfway over the frozen lake, the ice starts to sing.",
              Skill::STEALTH, 12, "Flat on your stomachs, you all reach the other side.", TravelResult::INSPIRATION,
              "It breaks. The water is colder than anything you know.", TravelResult::HURT}},
        {{BiomeKind::COAST}, {"The tide", "The path along the cliffs gets smaller, and the water gets higher.",
              Skill::ATHLETICS, 12, "You climb up and find a nest full of eggs. Breakfast!", TravelResult::HEAL,
              "The waves throw you against the rocks.", TravelResult::HURT}},
    };
    return options;
}

TravelEvent PickTravelEvent(const Biome* biome, const std::vector<TravelEvent>& own)
{
    std::vector<const TravelEvent*> fitting;
    for (const EventOption& option : EventOptions())
    {
        if (option.kinds.empty())
            fitting.push_back(&option.event);
        else if (biome != nullptr && option.kinds.count(biome->GetKind()) > 0)
            fitting.insert(fitting.end(), 3, &option.event);   // the ones that fit here come more often
    }

    for (const TravelEvent& event : own)   // made for this campaign, so they come more often too
    {
        if (!event.land || (biome != nullptr && *event.land == biome->GetKind()))
            fitting.insert(fitting.end(), 3, &event);
    }

    static std::string last;   // not the same one twice in a row
    fitting.erase(std::remove_if(fitting.begin(), fitting.end(), [](const TravelEvent* e) { return e->title == last; }), fitting.end());
    // shortcut: a D100 can't reach past the 100th entry, use a bigger roll if a campaign gets ~25 events of its own
    const TravelEvent& picked = *fitting[Dice::RollDice(DiceTypes::D100) % fitting.size()];
    last = picked.title;
    return picked;
}

struct Wanderer
{
    Kinds kinds;
    const char* name;
    const char* icon;
    int health;
    int body;   // strength and dexterity
    const char* weapon;
};

std::vector<std::unique_ptr<Enemy>> MakeWanderers(const Biome* biome, int players, int level, const Ruleset& rules)
{
    static const std::vector<Wanderer> options = {
        {{BiomeKind::FOREST, BiomeKind::SNOW, BiomeKind::PLAINS, BiomeKind::MOUNTAINS}, "Wolf", "wolf", 7, 12, "Dagger"},
        {{BiomeKind::FOREST, BiomeKind::CAVES, BiomeKind::JUNGLE, BiomeKind::SWAMP}, "Giant spider", "spider", 8, 12, "Dagger"},
        {{BiomeKind::DESERT, BiomeKind::JUNGLE, BiomeKind::SWAMP, BiomeKind::COAST}, "Giant snake", "snake", 8, 12, "Dagger"},
        {{BiomeKind::MOUNTAINS, BiomeKind::CAVES, BiomeKind::PLAINS}, "Goblin", "goblin", 7, 12, "Shortsword"},
        {{BiomeKind::SWAMP, BiomeKind::CAVES, BiomeKind::VOLCANIC}, "Slime", "slime", 12, 10, "Mace"},
        {{BiomeKind::DESERT, BiomeKind::VOLCANIC, BiomeKind::SNOW}, "Skeleton", "skeleton", 9, 11, "Shortsword"},
        {{BiomeKind::PLAINS, BiomeKind::FOREST, BiomeKind::COAST, BiomeKind::DESERT}, "Bandit", "bandit", 9, 12, "Shortsword"},
    };
    std::vector<const Wanderer*> fitting;
    for (const Wanderer& w : options)
    {
        if (w.kinds.count(biome != nullptr ? biome->GetKind() : BiomeKind::PLAINS) > 0)
            fitting.push_back(&w);
    }
    const Wanderer& chosen = *fitting[Dice::RollDice(DiceTypes::D100) % fitting.size()];

    // One less than the players, and a bit stronger for every level the players have
    std::vector<std::unique_ptr<Enemy>> enemies;
    const int amount = players < 3 ? 1 : players - 1;
    for (int i = 0; i < amount; i++)
    {
        auto enemy = CharacterFactory::CreateEnemy(CharacterRace::HUMAN, CharacterClass::FIGHTER, rules);
        enemy->SetName(std::string(chosen.name) + (amount > 1 ? " " + std::to_string(i + 1) : ""));
        enemy->SetIcon(chosen.icon);
        enemy->SetChallangeRating(level < 3 ? 0.25f : 0.5f);
        enemy->SetMaxHealth(chosen.health + 5 * (level - 1));
        enemy->SetHealth(enemy->GetMaxHealth());
        for (const StatType stat : {StatType::STRENGTH, StatType::DEXTERITY})
            enemy->SetStat(stat, std::min(20, chosen.body + level - 1), rules);
        enemy->Equip(enemy->AddCopy(*CreateDefaultItem(chosen.weapon, 1)));
        enemies.push_back(std::move(enemy));
    }
    return enemies;
}

} // namespace cforge
