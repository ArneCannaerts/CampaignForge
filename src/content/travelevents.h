#ifndef TRAVELEVENTS_H
#define TRAVELEVENTS_H

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "mechanics/check.h"
#include "world/biome.h"

namespace cforge
{

class Enemy;
class Ruleset;

// What a journey can bring besides a fight
enum class TravelResult
{
    NOTHING,
    HURT,          // everybody loses a bit of health
    HEAL,          // everybody gets a bit of health back
    INSPIRATION    // for who rolled
};

inline std::string ToString(TravelResult value)
{
    switch (value)
    {
    case TravelResult::NOTHING: return "Nothing";
    case TravelResult::HURT: return "Everybody loses health";
    case TravelResult::HEAL: return "Everybody gets health back";
    case TravelResult::INSPIRATION: return "Who rolled is inspired";
    }
    return "Unknown";
}

// Something that happens on the road. One of the players rolls for it.
struct TravelEvent
{
    std::string title;
    std::string story;
    Skill skill;
    int needed;
    std::string successText;
    TravelResult success;
    std::string failureText;
    TravelResult failure;
    std::optional<BiomeKind> land = std::nullopt;   // only for events of a campaign, nothing = everywhere
};

// One that fits the landscape, picked at random from the built-in events and those of the campaign ('own').
// Without a biome it is open land.
TravelEvent PickTravelEvent(const Biome* biome, const std::vector<TravelEvent>& own = {});

// Wandering enemies that fit the landscape. They don't belong to the campaign, so whoever asks owns them.
std::vector<std::unique_ptr<Enemy>> MakeWanderers(const Biome* biome, int players, int level, const Ruleset& rules);

} // namespace cforge

#endif // TRAVELEVENTS_H
