#ifndef TRAVELEVENTS_H
#define TRAVELEVENTS_H

#include <memory>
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
};

// One that fits the landscape, picked at random. Without a biome it is open land.
TravelEvent PickTravelEvent(const Biome* biome);

// Wandering enemies that fit the landscape. They don't belong to the campaign, so whoever asks owns them.
std::vector<std::unique_ptr<Enemy>> MakeWanderers(const Biome* biome, int players, int level, const Ruleset& rules);

} // namespace cforge

#endif // TRAVELEVENTS_H
