#include "content/ambience.h"

#include "world/biome.h"
#include "world/city.h"
#include "world/interior.h"
#include "world/shop.h"
#include "world/poi.h"

namespace cforge
{

using Texts = std::vector<std::string>;

static std::string Pick(const Texts& texts, int number)
{
    return texts[static_cast<std::size_t>(number) % texts.size()];
}

bool IsUnderRoof(const POI* place)
{
    return place != nullptr && (place->GetKind() == POIKind::INTERIOR || place->GetKind() == POIKind::DUNGEON
                                || (place->GetKind() == POIKind::SHOP && place->GetParent() != nullptr));
}

static std::string SkyText(PartOfDay time, Weather weather, int number)
{
    const bool night = time == PartOfDay::NIGHT;
    switch (weather)
    {
    case Weather::RAIN:
        return night ? Pick({"Rain drums on everything in the dark.", "It rains so hard that your torch hisses."}, number)
                     : Pick({"Rain runs down your neck.", "The rain turns every path into a small river.", "Thunder rolls, far away."}, number);
    case Weather::FOG:
        return Pick({"The fog is so thick that sounds come from everywhere at once.", "Shapes move in the fog. Probably trees."}, number);
    case Weather::SNOW:
        return Pick({"Snow falls without a sound.", "Your breath hangs in the air like smoke."}, number);
    case Weather::HOT:
        return Pick({"The air trembles above the ground.", "Even your shadow looks for shade."}, number);
    case Weather::CLOUDY:
        return night ? "There is no moon tonight." : Pick({"Grey clouds hang low.", "The wind smells like rain."}, number);
    case Weather::CLEAR:
        break;
    }
    switch (time)
    {
    case PartOfDay::MORNING: return Pick({"The sun is just up and the grass is still wet.", "Birds are louder than your thoughts."}, number);
    case PartOfDay::AFTERNOON: return Pick({"The sun stands high.", "It is a warm and lazy afternoon."}, number);
    case PartOfDay::EVENING: return Pick({"The sky turns red and the shadows get long.", "The first star is out."}, number);
    case PartOfDay::NIGHT: return Pick({"Thousands of stars look down on you.", "The moon is bright enough to see your own hands."}, number);
    }
    return "";
}

static std::string WildText(const Biome* biome, PartOfDay time, int number)
{
    if (time == PartOfDay::NIGHT)
        return Pick({"An owl calls. Something else answers.", "Two small lights look at you from the dark, and are gone.",
                     "A branch breaks, not far from you."}, number);
    if (biome == nullptr)
        return Pick({"A lonely cart rolls by, and the driver lifts a hat.", "Far away, smoke rises from a chimney."}, number);
    switch (biome->GetKind())
    {
    case BiomeKind::FOREST: return Pick({"A deer looks at you, and is gone.", "A woodpecker works on an old oak."}, number);
    case BiomeKind::MOUNTAINS: return Pick({"An eagle draws circles above you.", "Goats watch you from an impossible place."}, number);
    case BiomeKind::CAVES: return Pick({"Water drips, and the echo counts along.", "Bats hang above you in long rows."}, number);
    case BiomeKind::JUNGLE: return Pick({"Monkeys scream at you from the trees.", "A bright green bird repeats your last word."}, number);
    case BiomeKind::DESERT: return Pick({"A lizard runs over the hot sand on two legs.", "The wind wipes out your footprints."}, number);
    case BiomeKind::SNOW: return Pick({"The tracks of a fox cross your path.", "The ice cracks somewhere below you."}, number);
    case BiomeKind::PLAINS: return Pick({"Farmers wave from a field.", "A hare runs from under your feet."}, number);
    case BiomeKind::SWAMP: return Pick({"Bubbles rise from the black water.", "A thousand frogs stop singing at the same time."}, number);
    case BiomeKind::COAST: return Pick({"Gulls fight over a fish.", "White sails move along the horizon."}, number);
    case BiomeKind::VOLCANIC: return Pick({"The ground is warm under your boots.", "Ash falls like grey snow."}, number);
    }
    return "";
}

static std::string InsideText(InteriorKind kind, PartOfDay time, int number)
{
    const bool late = time == PartOfDay::NIGHT;
    switch (kind)
    {
    case InteriorKind::INN:
        return late ? Pick({"The last guest sleeps with his head on the bar.", "The fire is almost out, and somebody snores upstairs."}, number)
                    : Pick({"Somebody plays the lute, badly. Nobody minds.", "Two farmers argue about a cow.",
                            "A dog sleeps in front of the fire, right in everybody's way."}, number);
    case InteriorKind::TEMPLE: return Pick({"Candles flicker, although there is no wind.", "An old woman prays in the first row."}, number);
    case InteriorKind::HOUSE: return Pick({"A floorboard creaks above you.", "It smells like old bread and wood."}, number);
    case InteriorKind::HALL: return Pick({"Your footsteps echo.", "The people in the paintings follow you with their eyes."}, number);
    case InteriorKind::CHAMBER: return Pick({"Dust dances in the light of your torch.", "It is quiet. Too quiet."}, number);
    case InteriorKind::CELLAR: return Pick({"It smells like wet stone.", "Something scratches behind the wall."}, number);
    }
    return "";
}

static std::string LandLook(const Biome* biome)
{
    if (biome == nullptr)
        return "Open land, with low hills as far as you can see. There is no road and no house here.";
    switch (biome->GetKind())
    {
    case BiomeKind::FOREST: return "Old trees stand close together, and their roots make every step a small climb. Only here and there, light falls on the moss.";
    case BiomeKind::MOUNTAINS: return "Grey walls of stone rise on every side. The path is as wide as one boot, and the wind pulls at your cloak.";
    case BiomeKind::CAVES: return "The ceiling comes down low, and then it is gone in the dark. Stone teeth grow from the floor.";
    case BiomeKind::JUNGLE: return "Everything is green, wet and alive. You have to cut your way through leaves as big as a shield.";
    case BiomeKind::DESERT: return "Yellow dunes roll to the horizon like a sea that stands still. There is no shade, only heat.";
    case BiomeKind::SNOW: return "The land is white and silent. Every step breaks through a thin crust of ice.";
    case BiomeKind::PLAINS: return "Tall grass moves in waves, and you can see for miles. So can everybody else.";
    case BiomeKind::SWAMP: return "Black water lies between islands of reed. The ground gives way under your feet, and something bubbles.";
    case BiomeKind::COAST: return "Waves break on dark rocks, and salt sticks to your lips. The beach is full of things that the sea didn't want.";
    case BiomeKind::VOLCANIC: return "The ground is black and cracked, with a red glow deep down. Ash falls on your shoulders.";
    }
    return "";
}

// The land around a town or castle, in one sentence
static std::string Surroundings(const Biome* biome)
{
    if (biome == nullptr)
        return "";
    switch (biome->GetKind())
    {
    case BiomeKind::FOREST: return " The trees of the forest stand right behind the last houses.";
    case BiomeKind::MOUNTAINS: return " It clings to the side of the mountain, one street above the other.";
    case BiomeKind::CAVES: return " Hundreds of lamps hang from the ceiling of the cave, like stars.";
    case BiomeKind::JUNGLE: return " Vines hang over every roof, as if the jungle wants it back.";
    case BiomeKind::DESERT: return " The walls are the color of sand, and everybody lives in the shade.";
    case BiomeKind::SNOW: return " Snow lies thick on the roofs, and every chimney smokes.";
    case BiomeKind::PLAINS: return " Fields lie all around it, with a mill that turns slowly.";
    case BiomeKind::SWAMP: return " Everything stands on poles, and wooden bridges connect the doors.";
    case BiomeKind::COAST: return " It smells like fish and salt, and nets hang between the houses.";
    case BiomeKind::VOLCANIC: return " It is built from black stone, and a layer of ash lies on every window.";
    }
    return "";
}

std::string LookOf(const POI* place, const Biome* biome)
{
    if (place == nullptr)
        return LandLook(biome);
    if (!place->GetDescription().empty())
        return place->GetDescription();

    int number = 0;   // the same place always looks the same
    for (const char c : place->GetName())
        number += static_cast<unsigned char>(c);
    const std::string& name = place->GetName();
    switch (place->GetKind())
    {
    case POIKind::CITY:
    {
        const int people = static_cast<const City&>(*place).GetPopulation();
        std::string text;
        if (people < 100)
            text = Pick({"A handful of crooked houses around a well. That is all of " + name + ". Curtains move when you walk by.",
                         name + " is so small that a dog on a rope is the town guard."}, number);
        else if (people < 2000)
            text = Pick({"The houses of " + name + " lean against each other around a muddy square. A few people stop talking when they see you.",
                         "A wooden gate, one long street and a crooked tower: this is " + name + ". Everybody here knows everybody, and nobody knows you."}, number);
        else
            text = Pick({"High walls, a gate as big as a house, and behind it the noise of a thousand voices: " + name + ". You are pushed along by the crowd.",
                         "The towers of " + name + " could be seen an hour ago. Now you stand between the merchants, the beggars and the nobles, and nobody even looks up."}, number);
        return text + Surroundings(place->GetBiome());
    }
    case POIKind::CASTLE:
        return Pick({"The walls of " + name + " throw a long shadow. Guards look down on you from between the battlements.",
                     "A drawbridge, a dark gate, and above it the banner of " + name + ". The chains are thicker than your arm."}, number)
               + Surroundings(place->GetBiome());
    case POIKind::DUNGEON:
        return Pick({"A dark opening, with old signs cut in the stone around it. The air that comes out of " + name + " is cold and old.",
                     "Broken stairs go down into the dark. Somebody wrote on the wall: go back.",
                     "Weeds grow over the walls of " + name + ". The dust on the floor shows footprints, and they only go in."}, number);
    case POIKind::ENEMIES:
        return Pick({"The grass is trampled, and the remains of a fire still smoke. You are not alone here.",
                     "Bones lie around, picked clean. Something moves behind the rocks."}, number);
    case POIKind::SHOP:
        if (place->GetParent() == nullptr)   // a merchant out in the world
            return "A wagon full of crates stands here, with a small fire next to it. " + name + " looks you over and starts to unpack."
                   + Surroundings(place->GetBiome());
        return Pick({"Shelves up to the ceiling, full of things you need and things you never heard of. A little bell rings when the door opens.",
                     "It is hard to walk here without knocking something over. Every object has a tag with a price that is too high."}, number);
    case POIKind::INTERIOR:
        break;
    }
    switch (static_cast<const Interior&>(*place).GetType())
    {
    case InteriorKind::INN: return Pick({"A low room full of smoke, laughter and the smell of stew. The tables are scratched with a hundred names.",
                                         "A big fire, a long bar and a stair that creaks. All eyes turn to the door when you come in."}, number);
    case InteriorKind::TEMPLE: return "Colored light falls through the high windows on rows of worn benches. Your whisper comes back to you.";
    case InteriorKind::HOUSE: return Pick({"A small room with a table, a bed and a cold hearth. Somebody lives here, and left in a hurry.",
                                           "Herbs hang from the ceiling, and a chair still rocks a little."}, number);
    case InteriorKind::HALL: return "Pillars carry a painted ceiling, high above a table for fifty guests. The far end is lost in shadow.";
    case InteriorKind::CHAMBER: return Pick({"A square room with bare walls. Something heavy was dragged over this floor.",
                                             "Your torch lights up faded paintings: a crown, a fire, and people who run."}, number);
    case InteriorKind::CELLAR: return "Steep steps lead down between barrels and spider webs. It is colder here than it should be.";
    }
    return "";
}

std::string AmbientText(const POI* place, const Biome* biome, int hours, int number)
{
    const PartOfDay time = PartOfDayAt(hours);
    if (place != nullptr && place->GetKind() == POIKind::INTERIOR)
        return InsideText(static_cast<const Interior&>(*place).GetType(), time, number);
    if (place != nullptr && place->GetKind() == POIKind::SHOP && place->GetParent() != nullptr)
        return time == PartOfDay::NIGHT ? "Only one candle is still burning."
                                        : Pick({"A customer leaves with a very big parcel.", "A cat walks over the counter as if it owns the place."}, number);
    if (IsUnderRoof(place))
        return Pick({"Cold air comes from below.", "Your torch makes the shadows walk along with you.", "Somewhere, a stone falls."}, number);

    const std::string sky = SkyText(time, WeatherAt(hours, biome), number);
    if (place == nullptr || place->GetKind() == POIKind::ENEMIES || place->GetKind() == POIKind::SHOP)
        return sky + " " + WildText(biome, time, number / 3);
    if (place->GetKind() == POIKind::CASTLE)
        return sky + " " + (time == PartOfDay::NIGHT ? "A guard walks along the wall with a torch." : Pick({"Guards change places at the gate.", "Flags snap in the wind."}, number / 3));

    switch (time)
    {
    case PartOfDay::MORNING: return sky + " " + Pick({"The baker opens the shutters and the whole street smells like bread.", "A rooster tells everybody to get up."}, number / 3);
    case PartOfDay::AFTERNOON: return sky + " " + Pick({"Children chase a chicken through the street.", "Two merchants shout the same price."}, number / 3);
    case PartOfDay::EVENING: return sky + " " + Pick({"One by one, the lamps go on.", "People hurry home, and music starts somewhere."}, number / 3);
    case PartOfDay::NIGHT: return sky + " " + Pick({"The streets are empty, except for a cat.", "Behind one window, a candle still burns."}, number / 3);
    }
    return sky;
}

std::vector<std::string> StreetTalk(PartOfDay time, Weather weather)
{
    std::vector<std::string> lines;
    switch (time)
    {
    case PartOfDay::MORNING: lines = {"Fresh bread!", "Good morning!", "Mind your step!"}; break;
    case PartOfDay::AFTERNOON: lines = {"Apples, two for one!", "Have you seen my chicken?", "Out of the way!"}; break;
    case PartOfDay::EVENING: lines = {"Time for an ale.", "Close the gate!", "Did you lock the door?"}; break;
    case PartOfDay::NIGHT: lines = {"Who goes there?", "All is well!", "Hic!"}; break;
    }
    if (weather == Weather::RAIN)
        lines.push_back("My boots are full of water.");
    if (weather == Weather::FOG)
        lines.push_back("I can't see my own feet.");
    if (weather == Weather::HOT)
        lines.push_back("Water! Cold water!");
    return lines;
}

} // namespace cforge
