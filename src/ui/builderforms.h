#ifndef BUILDERFORMS_H
#define BUILDERFORMS_H

#include <vector>

#include "world/area.h"

class Biome;
class Campaign;
class Character;
class Enemy;
class NPC;
class POI;
class Quest;
class QWidget;

// The enemies of the campaign, or the NPCs
std::vector<Character*> GetCharacters(const Campaign& campaign, bool enemies);

// The forms of the campaign builder. Each one opens a window, adds what was filled in to the
// campaign and returns true, or returns false if it was cancelled.
// Places, NPCs and enemies go in two steps: first the general things, then their details.
bool AddBiomeForm(QWidget* parent, Campaign& campaign, const std::vector<Coordinate>& outline);   // drawn on the map
bool AddPoiForm(QWidget* parent, Campaign& campaign, Coordinate position);
bool AddNpcForm(QWidget* parent, Campaign& campaign);
bool AddEnemyForm(QWidget* parent, Campaign& campaign);
bool AddItemForm(QWidget* parent, Campaign& campaign);
bool AddQuestForm(QWidget* parent, Campaign& campaign);

// Change something that already exists. For places, NPCs and enemies this is also the second step.
void BiomeDetailsForm(QWidget* parent, Biome& biome);
void QuestDetailsForm(QWidget* parent, Campaign& campaign, Quest& quest);
void PoiDetailsForm(QWidget* parent, Campaign& campaign, POI& poi);
void NpcDetailsForm(QWidget* parent, Campaign& campaign, NPC& npc);
void EnemyDetailsForm(QWidget* parent, Campaign& campaign, Enemy& enemy);

#endif // BUILDERFORMS_H
