#ifndef BUILDERFORMS_H
#define BUILDERFORMS_H

#include <vector>

#include "world/area.h"

class QWidget;

namespace cforge
{

class Biome;
class Campaign;
class Character;
class Enemy;
class EnemyGroup;
class Item;
class NPC;
class POI;
class Quest;

// The enemies of the campaign, or the NPCs
std::vector<Character*> GetCharacters(const Campaign& campaign, bool enemies);

// The items by category and name, and the places with the places inside them right after them
std::vector<Item*> GetSortedItems(const Campaign& campaign);
std::vector<POI*> GetSortedPlaces(const Campaign& campaign);

// The forms of the campaign builder. Each one opens a window, adds what was filled in to the
// campaign and returns true, or returns false if it was cancelled.
// Places, NPCs and enemies go in two steps: first the general things, then their details.
// 'outline' was drawn on the map. Behind = the other biomes stay on top of it.
bool AddBiomeForm(QWidget* parent, Campaign& campaign, const std::vector<Coordinate>& outline, bool behind);
bool GenerateBiomesForm(QWidget* parent, Campaign& campaign);   // random ones, they replace the old ones
// A place or enemies, on the map inside 'outer' (nullptr = on the map of the world)
bool AddPoiForm(QWidget* parent, Campaign& campaign, Coordinate position, const POI* outer);
bool AddNpcForm(QWidget* parent, Campaign& campaign);
bool AddEnemyForm(QWidget* parent, Campaign& campaign);
bool AddGroupForm(QWidget* parent, Campaign& campaign);
bool AddItemForm(QWidget* parent, Campaign& campaign);
bool AddQuestForm(QWidget* parent, Campaign& campaign);
bool AddTravelEventForm(QWidget* parent, Campaign& campaign);
bool AddRecipeForm(QWidget* parent, Campaign& campaign);
bool RulesForm(QWidget* parent, Campaign& campaign);   // custom campaigns: change the rules of the game
bool AbilitiesForm(QWidget* parent, Campaign& campaign);   // custom campaigns: own class abilities

// Change something that already exists. For places, NPCs and enemies this is also the second step.
void BiomeDetailsForm(QWidget* parent, Campaign& campaign, Biome& biome);
void QuestDetailsForm(QWidget* parent, Campaign& campaign, Quest& quest);
void PoiDetailsForm(QWidget* parent, Campaign& campaign, POI& poi);
void NpcDetailsForm(QWidget* parent, Campaign& campaign, NPC& npc);
void EnemyDetailsForm(QWidget* parent, Campaign& campaign, Enemy& enemy);
void GroupDetailsForm(QWidget* parent, Campaign& campaign, EnemyGroup& group);
void ItemDetailsForm(QWidget* parent, Campaign& campaign, Item& item);
void TravelEventDetailsForm(QWidget* parent, Campaign& campaign, int number);
void RecipeDetailsForm(QWidget* parent, Campaign& campaign, int number);

} // namespace cforge

#endif // BUILDERFORMS_H
