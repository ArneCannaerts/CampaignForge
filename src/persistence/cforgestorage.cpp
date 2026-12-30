#include "cforgestorage.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "inventory/weapon.h"
#include "inventory/armor.h"
#include "inventory/equipment.h"
#include "inventory/consumable.h"
#include "inventory/material.h"
#include "effect/healeffect.h"
#include "effect/damageeffect.h"
#include "effect/statmodifiereffect.h"
#include "world/biome.h"
#include "world/forest.h"
#include "world/mountain.h"
#include "world/caves.h"
#include "world/jungle.h"
#include "world/desert.h"
#include "world/snow.h"
#include "world/plains.h"
#include "world/swamp.h"
#include "world/coast.h"
#include "world/volcanic.h"
#include "world/city.h"
#include "world/castle.h"
#include "world/dungeon.h"
#include "world/enemyspot.h"
#include "world/interior.h"
#include "world/shop.h"
#include "world/poi.h"
#include "mechanics/ruleset/customruleset.h"
#include "mechanics/ruleset/dnd5eruleset.h"
#include "campaign/player.h"

namespace cforge
{

// Vereiste 58: useful (non trivial) usage of an external library (not Qt)
// nlohmann/json zet de hele campaign (kaart, characters, items, quests) om naar JSON in een
// .cforge-bestand en leest het terug, met controle op ontbrekende of foute waarden.
using json = nlohmann::json;

//save helpers

static json SaveDice(const DiceRoll& roll)
{
    // DiceTypes holds the number of sides (D6 = 6), so it is saved as that number
    return {{"count", roll.GetCount()}, {"die", static_cast<int>(roll.GetDie())}, {"bonus", roll.GetBonus()}};
}

static json SaveRules(const CustomRules& rules)
{
    json hitDie = json::object();
    for (const auto& [characterClass, die] : rules.hitDie)
        hitDie[ToString(characterClass)] = die;
    json abilities = json::array();
    for (const auto& [characterClass, own] : rules.abilities)
    {
        for (const Ability& a : own)
            abilities.push_back({{"class", ToString(characterClass)}, {"name", a.name}, {"description", a.description},
                                 {"level", a.level}, {"uses", a.uses}, {"bonusAction", a.isBonus},
                                 {"kind", ToString(a.kind)}, {"target", ToString(a.target)}, {"dice", SaveDice(a.dice)},
                                 {"damageType", ToString(a.damageType)}, {"stat", ToString(a.stat)},
                                 {"saveStat", ToString(a.saveStat)}, {"condition", ToString(a.condition)}, {"hits", a.hits}});
    }
    json removed = json::array();
    for (const auto& [characterClass, names] : rules.removedAbilities)
    {
        for (const std::string& name : names)
            removed.push_back({{"class", ToString(characterClass)}, {"name", name}});
    }
    return {{"removedAbilities", removed}, {"abilities", abilities}, {"maxStat", rules.maxStat}, {"averageStat", rules.averageStat}, {"pointsPerModifier", rules.pointsPerModifier},
            {"levelXp", rules.levelXp}, {"proficiency", rules.proficiency}, {"proficiencyEvery", rules.proficiencyEvery},
            {"hitDie", hitDie}, {"baseArmorClass", rules.baseArmorClass}, {"meleeStat", ToString(rules.meleeStat)},
            {"rangedStat", ToString(rules.rangedStat)}, {"magicStat", ToString(rules.magicStat)},
            {"criticalFrom", rules.criticalFrom}, {"missUpTo", rules.missUpTo},
            {"initiativeDie", static_cast<int>(rules.initiativeDie)}, {"enemyXpPercent", rules.enemyXpPercent}};
}

json SaveCampaignData(const Campaign& campaign)
{
    json data;
    data["name"] = campaign.GetName();
    data["desc"] = campaign.GetDescription();
    data["prologue"] = campaign.GetPrologue();
    data["prologueVideo"] = campaign.GetPrologueVideo();
    data["custom"] = campaign.IsCustom();
    data["minPlayers"] = campaign.GetMinPlayers();
    data["maxPlayers"] = campaign.GetMaxPlayers();
    data["statMethod"] = ToString(campaign.GetStatMethod());
    data["statPoints"] = campaign.GetStatPoints();
    data["pointsPerLevel"] = campaign.GetPointsPerLevel();
    if (campaign.HasPartyPosition())
        data["party"] = {{"x", campaign.GetPartyPosition().x}, {"y", campaign.GetPartyPosition().y}};
    data["hours"] = campaign.GetHours();
    data["gold"] = campaign.GetGold();
    data["startingItems"] = campaign.GetStartingItems();   // a list of IDs
    data["ruleset"] = campaign.GetRuleset().GetName();
    if (const auto* custom = dynamic_cast<const CustomRuleset*>(&campaign.GetRuleset()))
        data["rules"] = SaveRules(custom->GetRules());
    return data;
}

// Position of a quest in the campaign's quest list (-1 if it isn't there).
// Other objects refer to a quest by this number.
static int QuestIndex(const Campaign& campaign, const Quest* quest)
{
    // Vereiste 38: at least 4 useful const references for variables
    // Bij het opslaan wordt de lijst quests enkel gelezen. Een vector met unique_ptrs kan niet
    // gekopieerd worden, dus is een const referentie nodig.
    const std::vector<std::unique_ptr<Quest>>& quests = campaign.GetQuests();
    for (std::size_t i = 0; i < quests.size(); ++i)
    {
        if (quests[i].get() == quest)
            return static_cast<int>(i);
    }
    return -1;
}

// Position of a player character in the "playerCharacters" list that SaveCharacters writes
// (-1 if it isn't there). It counts only the characters that end up in that list.
static int PlayerCharacterIndex(const Campaign& campaign, const Character* character)
{
    int index = 0;
    for (const std::unique_ptr<Character>& i : campaign.GetCharacters())
    {
        if (i.get() == character)
            return index;
        if (i->EarnsXp())
            ++index;
    }
    return -1;
}

// Written further down, but the quests need them too
static int NpcIndex(const Campaign& campaign, const Character* npc);
static int EnemyIndex(const Campaign& campaign, const Character* enemy);

// Position of a place in the map's list (-1 if it isn't there)
static int PoiIndex(const Campaign& campaign, const POI* poi)
{
    const std::vector<std::unique_ptr<POI>>& pois = campaign.GetMap().GetPois();
    for (std::size_t i = 0; i < pois.size(); ++i)
    {
        if (pois[i].get() == poi)
            return static_cast<int>(i);
    }
    return -1;
}

// Position of an enemy group in the campaign's list (-1 if it isn't there)
static int GroupIndex(const Campaign& campaign, const EnemyGroup* group)
{
    const std::vector<std::unique_ptr<EnemyGroup>>& groups = campaign.GetGroups();
    for (std::size_t i = 0; i < groups.size(); ++i)
    {
        if (groups[i].get() == group)
            return static_cast<int>(i);
    }
    return -1;
}

static json SaveGroups(const Campaign& campaign)
{
    json groups = json::array();
    for (const std::unique_ptr<EnemyGroup>& g : campaign.GetGroups())
    {
        json members = json::array();
        for (const GroupMember& m : g->GetMembers())
            members.push_back({{"enemy", EnemyIndex(campaign, m.enemy)}, {"amount", m.amount}});
        groups.push_back({{"name", g->GetName()}, {"members", members}});
    }
    return groups;
}

json SaveQuests(const Campaign& campaign)
{
    json quests = json::array();

    for (const std::unique_ptr<Quest>& i : campaign.GetQuests())
    {
        json q;
        q["title"] = i->GetTitle();
        q["description"] = i->GetDescription();
        q["status"] = ToString(i->GetStatus());
        q["goal"] = ToString(i->GetGoal());
        json npcs = json::array();
        json enemies = json::array();
        for (const Character* target : i->GetTargets())
        {
            if (target->IsEnemy())
                enemies.push_back(EnemyIndex(campaign, target));
            else
                npcs.push_back(NpcIndex(campaign, target));
        }
        q["targetNpcs"] = npcs;
        q["targetEnemies"] = enemies;
        q["targetGroup"] = GroupIndex(campaign, i->GetTargetGroup());   // -1 = none
        q["item"] = i->GetItem();
        q["place"] = PoiIndex(campaign, i->GetPlace());                 // -1 = none
        q["mustReturn"] = i->MustReturn();
        json after = json::array();
        for (const Quest* before : i->GetAfter())
            after.push_back(QuestIndex(campaign, before));
        q["after"] = after;
        q["startsByItself"] = i->StartsByItself();
        q["ending"] = i->GetEnding();
        quests.push_back(q);
    }
    return quests;
}

// ---- Items, inventory and loadout ----

// The effects of a consumable. GetKind() tells which class each one really is.
static json SaveEffects(const Consumable& consumable)
{
    json effects = json::array();

    for (const std::unique_ptr<Effect>& e : consumable.GetEffects())
    {
        json effect;
        effect["kind"] = ToString(e->GetKind());

        switch (e->GetKind())
        {
        case EffectKind::HEAL:
            effect["dice"] = SaveDice(static_cast<const HealEffect&>(*e).GetRoll());
            break;
        case EffectKind::DAMAGE:
        {
            const DamageEffect& damage = static_cast<const DamageEffect&>(*e);
            effect["dice"] = SaveDice(damage.GetRoll());
            effect["damageType"] = ToString(damage.GetDamageType());
            break;
        }
        case EffectKind::STAT_MODIFIER:
        {
            const StatModifierEffect& modifier = static_cast<const StatModifierEffect&>(*e);
            effect["stat"] = ToString(modifier.GetStat());
            effect["amount"] = modifier.GetAmount();
            break;
        }
        }
        effects.push_back(effect);
    }
    return effects;
}

// One item: the fields every item has, then the extra fields of its type
static json SaveItem(const Item& item)
{
    json data;
    data["id"] = item.GetID();
    data["type"] = ToString(item.GetType());
    data["name"] = item.GetName();
    data["description"] = item.GetDesc();
    data["icon"] = item.GetIcon();
    data["weight"] = item.GetWeight();
    data["value"] = item.GetValue();

    switch (item.GetType())
    {
    case ItemType::WEAPON:
    {
        const Weapon& weapon = static_cast<const Weapon&>(item);
        data["damage"] = SaveDice(weapon.GetDamage());
        data["damageType"] = ToString(weapon.GetDamageType());
        data["range"] = weapon.GetRange();
        data["category"] = ToString(weapon.GetCategory());
        data["canDualWield"] = weapon.CanDualWield();
        data["twoHands"] = weapon.TwoHandsRequired();
        break;
    }
    case ItemType::ARMOR:
    {
        const Armor& armor = static_cast<const Armor&>(item);
        data["armorClassBonus"] = armor.GetArmorClassBonus();
        data["slot"] = ToString(armor.GetSlot());
        data["category"] = ToString(armor.GetCategory());

        json resistances = json::object();
        for (const auto& [type, amount] : armor.GetResistances())
            resistances[ToString(type)] = amount;
        data["resistances"] = resistances;

        json requirements = json::object();
        for (const auto& [stat, amount] : armor.GetRequirements())
            requirements[ToString(stat)] = amount;
        data["requirements"] = requirements;
        break;
    }
    case ItemType::EQUIPMENT:
    {
        const Equipment& equipment = static_cast<const Equipment&>(item);
        data["category"] = ToString(equipment.GetCategory());
        data["slot"] = ToString(equipment.GetSlot());
        data["requiredHands"] = equipment.GetRequiredHands();
        break;
    }
    case ItemType::CONSUMABLE:
    {
        const Consumable& consumable = static_cast<const Consumable&>(item);
        data["duration"] = consumable.GetDuration();
        data["uses"] = consumable.GetUses();
        data["effects"] = SaveEffects(consumable);
        break;
    }
    case ItemType::MATERIAL:
    {
        const Material& material = static_cast<const Material&>(item);
        data["category"] = ToString(material.GetCategory());
        data["rarity"] = ToString(material.GetRarity());
        data["craftingValue"] = material.GetCraftingValue();
        break;
    }
    case ItemType::QUEST_ITEM:
    case ItemType::MISC:
        break;   // no extra fields
    }
    return data;
}

static json SaveInventory(const Inventory& inventory)
{
    // The inventory keeps its items in an unordered map, so sort by ID to get the same file every time
    std::vector<const Item*> sorted;
    for (const auto& entry : inventory.GetItems())
        sorted.push_back(entry.second.get());
    std::sort(sorted.begin(), sorted.end(),
              [](const Item* a, const Item* b) { return a->GetID() < b->GetID(); });

    json items = json::array();
    for (const Item* item : sorted)
        items.push_back(SaveItem(*item));

    json data;
    data["maxWeight"] = inventory.GetMaxWeight();
    data["items"] = items;
    return data;
}

// Equipped items are saved as IDs only; the items themselves are in the inventory
static json SaveArmor(const Loadout& loadout)
{
    json data = json::object();
    for (int i = 0; i < 6; i++)
    {
        std::optional<ItemID> id = loadout.GetArmor(static_cast<ArmorSlot>(i));
        if (id)
            data[ToString(static_cast<ArmorSlot>(i))] = *id;
    }
    return data;
}

static json SaveEquipment(const Loadout& loadout)
{
    json data = json::object();
    for (int i = 0; i <= static_cast<int>(EquipmentSlot::NONE); i++)
    {
        std::optional<ItemID> id = loadout.GetEquipment(static_cast<EquipmentSlot>(i));
        if (id)
            data[ToString(static_cast<EquipmentSlot>(i))] = *id;
    }
    return data;
}

static json SaveLoadout(const Loadout& loadout)
{
    json data;
    data["armor"] = SaveArmor(loadout);
    data["equipment"] = SaveEquipment(loadout);
    data["weapons"] = loadout.GetWeapons();   // a list of IDs
    return data;
}

// The fields every character has (player character, NPC and enemy)
static json SaveCharacterBase(const Character& character)
{
    // Vereiste 38: at least 4 useful const references for variables
    // info bevat onder andere naam en achtergrondverhaal. Via een const referentie worden die
    // strings niet gekopieerd om ze op te slaan.
    const CharacterInfo& info = character.GetInfo();

    json data;
    data["name"] = info.name;
    data["age"] = info.age;
    data["icon"] = info.icon;
    data["level"] = info.level;
    data["xp"] = info.xp;
    data["health"] = info.health;
    data["maxHealth"] = info.maxHealth;
    data["race"] = ToString(character.GetRace());
    data["class"] = ToString(character.GetCharacterClass());

    json stats;
    for (int s = 0; s < static_cast<int>(StatType::COUNT); ++s)
    {
        StatType type = static_cast<StatType>(s);
        stats[ToString(type)] = character.GetStat(type);
    }
    data["stats"] = stats;

    data["inventory"] = SaveInventory(character.GetInventory());
    data["loadout"] = SaveLoadout(character.GetLoadout());

    return data;
}

static json SavePlayerCharacter(const PlayerCharacter& player)
{
    json data = SaveCharacterBase(player);
    data["backstory"] = player.GetBackstory();
    data["inspiration"] = player.HasInspiration();
    data["usedAbilities"] = player.GetAllUses();
    data["locked"] = player.IsLocked();
    data["hasStats"] = player.HasStats();
    data["statPoints"] = player.GetStatPoints();
    return data;
}

// The drops of an enemy or a place: the ID of each item and its chance in percent
static json SaveDrops(const DropTable& table)
{
    json drops = json::array();
    for (const ItemDrop& drop : table.GetDrops())
        drops.push_back({{"item", drop.item}, {"chance", drop.chance}});
    return drops;
}

// Every item that exists in the campaign
static json SaveCampaignItems(const Campaign& campaign)
{
    json items = json::array();
    for (const std::unique_ptr<Item>& i : campaign.GetItems())
        items.push_back(SaveItem(*i));
    return items;
}

// Writes three separate lists: playerCharacters, npcs and enemies.
// IsEnemy() and EarnsXp() tell which kind a character is, so the static_cast below is safe.
json SaveCharacters(const Campaign& campaign)
{
    json players = json::array();
    json npcs = json::array();
    json enemies = json::array();

    for (const std::unique_ptr<Character>& i : campaign.GetCharacters())
    {
        json data = SaveCharacterBase(*i);

        if (i->IsEnemy())
        {
            const Enemy& enemy = static_cast<const Enemy&>(*i);
            data["challengeRating"] = enemy.GetChallangeRating();

            json immunities = json::array();
            for (DamageTypes type : enemy.GetImmunities())
                immunities.push_back(ToString(type));
            data["immunities"] = immunities;
            data["drops"] = SaveDrops(enemy.GetDrops());

            enemies.push_back(data);
        }
        else if (i->EarnsXp())
        {
            players.push_back(SavePlayerCharacter(static_cast<const PlayerCharacter&>(*i)));
        }
        else
        {
            const NPC& npc = static_cast<const NPC&>(*i);
            data["role"] = npc.GetRole();
            data["greeting"] = npc.GetGreeting();
            data["attitude"] = ToString(npc.GetAttitude());
            data["questGiver"] = npc.IsQuestGiver();
            data["locked"] = npc.IsLocked();

            json questIndexes = json::array();
            for (const Quest* q : npc.GetQuests())
                questIndexes.push_back(QuestIndex(campaign, q));
            data["quests"] = questIndexes;

            json topics = json::array();
            for (const Topic& topic : npc.GetTopics())
                {
                json t = {{"question", topic.question}, {"answer", topic.answer}, {"place", PoiIndex(campaign, topic.place)}};   // -1 = none
                if (topic.skill)
                {
                    t["skill"] = ToString(*topic.skill);
                    t["needed"] = topic.needed;
                    t["failure"] = topic.failure;
                }
                topics.push_back(t);
            }
            data["topics"] = topics;

            npcs.push_back(data);
        }
    }

    json result;
    result["playerCharacters"] = players;
    result["npcs"] = npcs;
    result["enemies"] = enemies;
    return result;
}

// Each player points at its character by position in the "playerCharacters" list (-1 = none)
json SavePlayers(const Campaign& campaign)
{
    json players = json::array();

    for (const std::unique_ptr<Player>& i : campaign.GetPlayers())
    {
        json p;
        p["name"] = i->GetName();
        p["character"] = PlayerCharacterIndex(campaign, i->GetCharacter());
        p["isLeader"] = i.get() == campaign.GetLeader();
        if (i->HasPosition())
        {
            p["position"] = {{"x", i->GetPosition().x}, {"y", i->GetPosition().y}};
            const std::vector<std::unique_ptr<POI>>& places = campaign.GetMap().GetPois();
            p["place"] = -1;   // in the wild
            for (int number = 0; number < static_cast<int>(places.size()); number++)
            {
                if (places[number].get() == i->GetPlace())
                    p["place"] = number;
            }
        }
        players.push_back(p);
    }
    return players;
}

json SaveCoords(const Area a)
{
    Coordinate tl = a.GetTopLeft();
    Coordinate br = a.GetBottomRight();

    json ctl = {{"x", tl.x}, {"y", tl.y}};
    json cbr = {{"x", br.x}, {"y", br.y}};
    json c = {{"topleft", ctl},{"bottomright", cbr}};
    return c;
}

// The extra field each kind of biome has (density for a forest, altitude for mountains, ...).
// GetKind() tells which class it really is, so the static_cast is safe.
static void SaveBiomeExtra(const Biome& b, json& biome)
{
    switch (b.GetKind())
    {
    case BiomeKind::FOREST:
        biome["density"] = static_cast<const Forest&>(b).GetDensity();
        break;
    case BiomeKind::MOUNTAINS:
        biome["altitude"] = static_cast<const Mountains&>(b).GetAltitude();
        break;
    case BiomeKind::CAVES:
        biome["depth"] = static_cast<const Caves&>(b).GetDepth();
        break;
    case BiomeKind::JUNGLE:
        biome["humidity"] = static_cast<const Jungle&>(b).GetHumidity();
        break;
    case BiomeKind::DESERT:
        biome["dayTemperature"] = static_cast<const Desert&>(b).GetDayTemperature();
        break;
    case BiomeKind::SNOW:
        biome["snowDepth"] = static_cast<const Snow&>(b).GetSnowDepth();
        break;
    case BiomeKind::PLAINS:
        biome["roadCoverage"] = static_cast<const Plains&>(b).GetRoadCoverage();
        break;
    case BiomeKind::SWAMP:
        biome["waterLevel"] = static_cast<const Swamp&>(b).GetWaterLevel();
        break;
    case BiomeKind::COAST:
        biome["tideRange"] = static_cast<const Coast&>(b).GetTideRange();
        break;
    case BiomeKind::VOLCANIC:
        biome["activity"] = static_cast<const Volcanic&>(b).GetActivity();
        break;
    }
}

// Position of a biome in the map's biome list (-1 if it isn't there)
static int BiomeIndex(const Map& map, const Biome* biome)
{
    const std::vector<std::unique_ptr<Biome>>& biomes = map.GetBiomes();
    for (std::size_t i = 0; i < biomes.size(); ++i)
    {
        if (biomes[i].get() == biome)
            return static_cast<int>(i);
    }
    return -1;
}

// Position of an NPC in the "npcs" list that SaveCharacters writes (-1 if it isn't there).
// It counts only the characters that end up in that list (not enemies, not player characters).
static int NpcIndex(const Campaign& campaign, const Character* npc)
{
    int index = 0;
    for (const std::unique_ptr<Character>& i : campaign.GetCharacters())
    {
        if (i.get() == npc)
            return index;
        if (!i->IsEnemy() && !i->EarnsXp())
            ++index;
    }
    return -1;
}

// Position of an enemy in the "enemies" list that SaveCharacters writes (-1 if it isn't there)
static int EnemyIndex(const Campaign& campaign, const Character* enemy)
{
    int index = 0;
    for (const std::unique_ptr<Character>& i : campaign.GetCharacters())
    {
        if (i.get() == enemy)
            return index;
        if (i->IsEnemy())
            ++index;
    }
    return -1;
}

static json SaveCoordinate(const Coordinate& c)
{
    return {{"x", c.x}, {"y", c.y}};
}

// The extra data each kind of POI has. Characters are saved as their position in the
// "npcs" or "enemies" list. GetKind() tells which class it really is, so the static_cast is safe.
static void SavePoiExtra(const POI& p, const Campaign& campaign, json& poi)
{
    switch (p.GetKind())
    {
    case POIKind::CITY:
    {
        const City& city = static_cast<const City&>(p);
        poi["population"] = city.GetPopulation();
        break;
    }
    case POIKind::CASTLE:
    {
        const Castle& castle = static_cast<const Castle&>(p);
        poi["guardCount"] = castle.GetGuardCount();
        poi["ruler"] = NpcIndex(campaign, castle.GetRuler());   // -1 = no ruler
        break;
    }
    case POIKind::DUNGEON:
    {
        const Dungeon& dungeon = static_cast<const Dungeon&>(p);
        poi["difficulty"] = dungeon.GetDifficulty();
        break;
    }
    case POIKind::INTERIOR:
        poi["type"] = ToString(static_cast<const Interior&>(p).GetType());
        break;
    case POIKind::SHOP:
    {
        json wares = json::array();
        for (const Ware& ware : static_cast<const Shop&>(p).GetWares())
            wares.push_back({{"item", ware.item}, {"price", ware.price}});
        poi["wares"] = wares;
        break;
    }
    case POIKind::ENEMIES:
        break;   // no fields of its own
    }
}

static json SavePuzzle(const Puzzle& puzzle)
{
    return {{"kind", ToString(puzzle.GetKind())},
            {"story", puzzle.GetStory()},
            {"hint", puzzle.GetHint()},
            {"answers", puzzle.GetAnswers()},
            {"pieces", puzzle.GetPieces()},
            {"size", puzzle.GetSize()},
            {"picture", puzzle.GetPicture()},
            {"solved", puzzle.IsSolved()}};
}

json SaveMap(const Campaign& campaign)
{
    json data;
    const Map& map = campaign.GetMap();
    const std::vector<std::unique_ptr<Biome>>& biomes = map.GetBiomes();
    const std::vector<std::unique_ptr<POI>>& pois = map.GetPois();

    json biomesaves = json::array();
    for (const std::unique_ptr<Biome>& b : biomes)
    {
        json biome;
        biome["name"] = b->GetName();
        biome["kind"] = ToString(b->GetKind());
        biome["area"] = SaveCoords(b->GetArea());
        json outline = json::array();
        for (const Coordinate c : b->GetOutline())
            outline.push_back(SaveCoordinate(c));
        biome["outline"] = outline;
        SaveBiomeExtra(*b, biome);
        if (!b->GetOwnKindName().empty())
            biome["ownKind"] = b->GetOwnKindName();
        if (b->GetOwnTravelCost())
            biome["travelCost"] = *b->GetOwnTravelCost();
        if (b->GetOwnDanger())
            biome["danger"] = *b->GetOwnDanger();
        biomesaves.push_back(biome);
    }
    data["biomes"] = biomesaves;

    json poisaves = json::array();
    for (const std::unique_ptr<POI>& p : pois)
    {
        json poi;
        poi["name"] = p->GetName();
        poi["kind"] = ToString(p->GetKind());
        poi["position"] = SaveCoordinate(p->GetCoordinates());
        poi["biome"] = BiomeIndex(map, p->GetBiome());   // position in "biomes" (-1 = none)
        poi["icon"] = p->GetIcon();
        poi["mapImage"] = p->GetMapImage();
        poi["description"] = p->GetDescription();
        if (!p->GetOwnKindName().empty())
            poi["ownKind"] = p->GetOwnKindName();
        if (p->GetOwnSafeToRest())
            poi["safeToRest"] = *p->GetOwnSafeToRest();
        poi["hiddenUntil"] = ToString(p->GetHiddenUntil());
        poi["revealQuest"] = QuestIndex(campaign, p->GetRevealQuest());   // -1 = none
        poi["revealItem"] = p->GetRevealItem();
        poi["revealPlace"] = PoiIndex(campaign, p->GetRevealPlace());     // -1 = none
        if (p->GetPuzzle())
            poi["puzzle"] = SavePuzzle(*p->GetPuzzle());
        poi["hinted"] = p->IsHinted();
        poi["parent"] = PoiIndex(campaign, p->GetParent());   // -1 = it lies on the map itself
        poi["drops"] = SaveDrops(p->GetDrops());
        json residents = json::array();
        for (const NPC* npc : p->GetResidents())
            residents.push_back(NpcIndex(campaign, npc));
        poi["residents"] = residents;
        json enemies = json::array();
        for (const Enemy* enemy : p->GetEnemies())
            enemies.push_back(EnemyIndex(campaign, enemy));
        poi["enemies"] = enemies;
        json groups = json::array();
        for (const EnemyGroup* group : p->GetGroups())
            groups.push_back(GroupIndex(campaign, group));
        poi["groups"] = groups;
        SavePoiExtra(*p, campaign, poi);
        poisaves.push_back(poi);
    }
    data["pois"] = poisaves;
    data["mapImage"] = map.GetMapImage();

    json roads = json::array();
    for (const Road& r : map.GetRoads())
    {
        json points = json::array();
        for (const Coordinate c : r.points)
            points.push_back(SaveCoordinate(c));
        roads.push_back({{"way", ToString(r.way)}, {"points", points}});
    }
    data["roads"] = roads;

    return data;
}

// Puts every part together into one JSON object: this is the whole content of the file
static json SaveTravelEvents(const Campaign& campaign)
{
    json events = json::array();
    for (const TravelEvent& e : campaign.GetTravelEvents())
    {
        json event = {{"title", e.title}, {"story", e.story}, {"skill", ToString(e.skill)}, {"needed", e.needed},
                      {"successText", e.successText}, {"success", ToString(e.success)},
                      {"failureText", e.failureText}, {"failure", ToString(e.failure)}};
        if (e.land)   // without it the event can happen everywhere
            event["land"] = ToString(*e.land);
        events.push_back(event);
    }
    return events;
}

static json SaveRecipes(const Campaign& campaign)
{
    json recipes = json::array();
    for (const Recipe& recipe : campaign.GetRecipes())
    {
        json ingredients = json::array();
        for (const Ingredient& i : recipe.ingredients)
            ingredients.push_back({{"item", i.item}, {"amount", i.amount}});
        recipes.push_back({{"result", recipe.result}, {"ingredients", ingredients}});
    }
    return recipes;
}

static json BuildSaveData(const Campaign& campaign)
{
    json root = SaveCampaignData(campaign);
    root["items"] = SaveCampaignItems(campaign);
    root["quests"] = SaveQuests(campaign);
    root["mainQuest"] = QuestIndex(campaign, campaign.GetMainQuest());   // -1 = none
    root["characters"] = SaveCharacters(campaign);
    root["groups"] = SaveGroups(campaign);
    root["players"] = SavePlayers(campaign);
    root["map"] = SaveMap(campaign);
    root["travelEvents"] = SaveTravelEvents(campaign);
    root["recipes"] = SaveRecipes(campaign);
    return root;
}

// Writes to "<file>.tmp" first and then renames it over the real file, so a crash halfway
// can never leave a half-written save behind.
// Vereiste 47: useful usage of (modern) file-I/O
// De save wordt met std::ofstream eerst in een .tmp-bestand geschreven en daarna met
// std::filesystem::rename over de oude gezet. Zo blijft bij een crash de vorige save heel.
static bool WriteFile(const json& root, const std::filesystem::path& path)
{
    std::filesystem::path temp = path;
    temp += ".tmp";

    std::ofstream file(temp);
    if (!file)
        return false;   // can't create the file (folder missing, no permission, ...)

    file << root.dump(4);   // the JSON as text, indented by 4 spaces
    file.close();
    if (file.fail())
    {
        std::error_code ignored;
        std::filesystem::remove(temp, ignored);
        return false;
    }

    std::error_code error;
    std::filesystem::rename(temp, path, error);   // replaces the old save
    if (error)
    {
        std::filesystem::remove(temp, error);
        return false;
    }
    return true;
}

bool CForgeStorage::Save(const Campaign& campaign, const std::filesystem::path& path) const
{
    return WriteFile(BuildSaveData(campaign), path);
}

bool CForgeStorage::SaveCharacter(const PlayerCharacter& character, const std::filesystem::path& path) const
{
    return WriteFile(SavePlayerCharacter(character), path);
}

// ---- Loading ----
// Everything below reads the JSON that the Save functions above wrote.
// .at("key") throws if a key is missing; Load turns those errors into a readable message.

// Turns a saved name like "Half-elf" back into its enum value.
// It tries every value of the enum and compares the ToString text.
template <typename E>
static E ParseEnum(const json& value, const char* what)
{
    const std::string text = value.get<std::string>();
    for (int i = 0; i < 100; i++)
    {
        if (ToString(static_cast<E>(i)) == text)
            return static_cast<E>(i);
    }
    throw std::runtime_error(std::string("Unknown ") + what + ": " + text);
}

// Gets entry 'index' from a list of pointers (the saved position numbers); -1 means "none"
template <typename T>
static T& PickFromList(const std::vector<T*>& list, int index, const char* what)
{
    if (index < 0 || index >= static_cast<int>(list.size()))
        throw std::runtime_error(std::string("Invalid ") + what + " number: " + std::to_string(index));
    return *list[index];
}

static DiceRoll LoadDice(const json& data)
{
    const int die = data.at("die").get<int>();
    if (die != 4 && die != 6 && die != 8 && die != 10 && die != 12 && die != 20 && die != 100)
        throw std::runtime_error("Invalid die: d" + std::to_string(die));

    return DiceRoll(data.at("count").get<int>(), static_cast<DiceTypes>(die), data.at("bonus").get<int>());
}

static std::unique_ptr<Effect> LoadEffect(const json& data)
{
    const EffectKind kind = ParseEnum<EffectKind>(data.at("kind"), "effect");

    switch (kind)
    {
    case EffectKind::HEAL:
        return std::make_unique<HealEffect>(LoadDice(data.at("dice")));
    case EffectKind::DAMAGE:
        return std::make_unique<DamageEffect>(LoadDice(data.at("dice")),
                                              ParseEnum<DamageTypes>(data.at("damageType"), "damage type"));
    case EffectKind::STAT_MODIFIER:
        return std::make_unique<StatModifierEffect>(ParseEnum<StatType>(data.at("stat"), "stat"),
                                                    data.at("amount").get<int>());
    }
    throw std::runtime_error("Unknown effect");
}

// One item: make the right class for its type, then fill in the common and the type fields
static std::unique_ptr<Item> LoadItem(const json& data)
{
    const ItemID id = data.at("id").get<int>();
    const ItemType type = ParseEnum<ItemType>(data.at("type"), "item type");

    std::unique_ptr<Item> item;

    switch (type)
    {
    case ItemType::WEAPON:
    {
        auto weapon = std::make_unique<Weapon>(id);
        weapon->SetDamage(LoadDice(data.at("damage")));
        weapon->SetDamageType(ParseEnum<DamageTypes>(data.at("damageType"), "damage type"));
        weapon->SetRange(data.at("range").get<int>());
        weapon->SetCategory(ParseEnum<WeaponCategory>(data.at("category"), "weapon category"));
        weapon->SetCanDualWield(data.at("canDualWield").get<bool>());
        weapon->SetHandRequirement(data.at("twoHands").get<bool>());
        item = std::move(weapon);
        break;
    }
    case ItemType::ARMOR:
    {
        auto armor = std::make_unique<Armor>(id);
        armor->SetArmorClassBonus(data.at("armorClassBonus").get<int>());
        armor->SetSlot(ParseEnum<ArmorSlot>(data.at("slot"), "armor slot"));
        armor->SetCategory(ParseEnum<ArmorCategory>(data.at("category"), "armor category"));

        for (const auto& [name, amount] : data.at("resistances").items())
            armor->SetResistance(ParseEnum<DamageTypes>(name, "damage type"), amount.get<float>());
        for (const auto& [name, amount] : data.at("requirements").items())
            armor->SetRequirement(ParseEnum<StatType>(name, "stat"), amount.get<int>());
        item = std::move(armor);
        break;
    }
    case ItemType::EQUIPMENT:
    {
        auto equipment = std::make_unique<Equipment>(id);
        equipment->SetCategory(ParseEnum<EquipmentCategory>(data.at("category"), "equipment category"));
        equipment->SetSlot(ParseEnum<EquipmentSlot>(data.at("slot"), "equipment slot"));
        equipment->SetRequiredHands(data.at("requiredHands").get<int>());
        item = std::move(equipment);
        break;
    }
    case ItemType::CONSUMABLE:
    {
        auto consumable = std::make_unique<Consumable>(id);
        consumable->SetDuration(data.at("duration").get<int>());
        consumable->SetUses(data.at("uses").get<int>());
        for (const json& effect : data.at("effects"))
            consumable->AddEffect(LoadEffect(effect));
        item = std::move(consumable);
        break;
    }
    case ItemType::MATERIAL:
    {
        auto material = std::make_unique<Material>(id);
        material->SetCategory(ParseEnum<MaterialCategory>(data.at("category"), "material category"));
        material->SetRarity(ParseEnum<MaterialRarity>(data.at("rarity"), "material rarity"));
        material->SetCraftingValue(data.at("craftingValue").get<int>());
        item = std::move(material);
        break;
    }
    case ItemType::QUEST_ITEM:
    case ItemType::MISC:
        throw std::runtime_error("This item type can't be loaded yet: " + ToString(type));
    }

    item->SetName(data.at("name").get<std::string>());
    item->SetDesc(data.at("description").get<std::string>());
    item->SetIcon(data.value("icon", ""));   // older files have no icons
    item->SetWeight(data.at("weight").get<float>());
    item->SetValue(data.at("value").get<float>());
    return item;
}

// Adds every saved item to the character's inventory
static void LoadInventory(Character& character, const json& data)
{
    character.SetMaxWeight(data.at("maxWeight").get<float>());

    for (const json& itemData : data.at("items"))
    {
        if (!character.AddItem(LoadItem(itemData)))
            throw std::runtime_error("Could not add item " + std::to_string(itemData.at("id").get<int>()));
    }
}

// Equips the saved item IDs again. The items must already be in the inventory.
static void LoadLoadout(Character& character, const json& data)
{
    std::vector<ItemID> ids;

    for (const auto& [slot, id] : data.at("armor").items())
        ids.push_back(id.get<int>());
    for (const auto& [slot, id] : data.at("equipment").items())
        ids.push_back(id.get<int>());
    for (const json& id : data.at("weapons"))
        ids.push_back(id.get<int>());

    for (ItemID id : ids)
    {
        if (!character.Equip(id))
            throw std::runtime_error("Could not equip item " + std::to_string(id));
    }
}

// A rule that isn't in the file keeps its 5e value
static CustomRules LoadRules(const json& data, const std::string& name)
{
    CustomRules rules;
    rules.name = name;
    rules.maxStat = data.value("maxStat", rules.maxStat);
    rules.averageStat = data.value("averageStat", rules.averageStat);
    rules.pointsPerModifier = data.value("pointsPerModifier", rules.pointsPerModifier);
    rules.levelXp = data.value("levelXp", rules.levelXp);
    rules.proficiency = data.value("proficiency", rules.proficiency);
    rules.proficiencyEvery = data.value("proficiencyEvery", rules.proficiencyEvery);
    const json hitDie = data.value("hitDie", json::object());
    for (const auto& [characterClass, die] : hitDie.items())
        rules.hitDie[ParseEnum<CharacterClass>(characterClass, "class")] = die.get<int>();
    rules.baseArmorClass = data.value("baseArmorClass", rules.baseArmorClass);
    if (data.contains("meleeStat"))
        rules.meleeStat = ParseEnum<StatType>(data.at("meleeStat"), "stat");
    if (data.contains("rangedStat"))
        rules.rangedStat = ParseEnum<StatType>(data.at("rangedStat"), "stat");
    if (data.contains("magicStat"))
        rules.magicStat = ParseEnum<StatType>(data.at("magicStat"), "stat");
    rules.criticalFrom = data.value("criticalFrom", rules.criticalFrom);
    rules.missUpTo = data.value("missUpTo", rules.missUpTo);
    const int die = data.value("initiativeDie", 20);
    if (die != 4 && die != 6 && die != 8 && die != 10 && die != 12 && die != 20 && die != 100)
        throw std::runtime_error("Unknown die: d" + std::to_string(die));
    rules.initiativeDie = static_cast<DiceTypes>(die);
    rules.enemyXpPercent = data.value("enemyXpPercent", rules.enemyXpPercent);
    for (const json& entry : data.value("abilities", json::array()))
    {
        Ability a;
        a.name = entry.at("name").get<std::string>();
        a.description = entry.value("description", "");
        a.level = entry.value("level", 1);
        a.uses = entry.value("uses", 0);
        a.isBonus = entry.value("bonusAction", false);
        a.kind = ParseEnum<AbilityKind>(entry.at("kind"), "ability kind");
        a.target = ParseEnum<AbilityTarget>(entry.at("target"), "ability target");
        a.dice = LoadDice(entry.at("dice"));
        a.damageType = ParseEnum<DamageTypes>(entry.at("damageType"), "damage type");
        a.stat = ParseEnum<StatType>(entry.at("stat"), "stat");
        a.saveStat = ParseEnum<StatType>(entry.at("saveStat"), "stat");
        a.condition = ParseEnum<Condition>(entry.at("condition"), "condition");
        a.hits = entry.value("hits", 1);
        rules.abilities[ParseEnum<CharacterClass>(entry.at("class"), "class")].push_back(a);
    }
    for (const json& entry : data.value("removedAbilities", json::array()))
        rules.removedAbilities[ParseEnum<CharacterClass>(entry.at("class"), "class")].insert(entry.at("name").get<std::string>());
    return rules;
}

// The fields every character has. The character already exists (with race and class).
static void LoadCharacterBase(Character& character, const json& data, const Ruleset& rules)
{
    character.SetName(data.at("name").get<std::string>());
    character.SetAge(data.at("age").get<int>());
    character.SetIcon(data.value("icon", ""));

    for (const auto& [name, value] : data.at("stats").items())
        character.SetStat(ParseEnum<StatType>(name, "stat"), value.get<int>(), rules);

    LoadInventory(character, data.at("inventory"));
    LoadLoadout(character, data.at("loadout"));

    // Level and XP have no setters: gain the XP, then level up as often as the XP allows
    character.GainXP(data.at("xp").get<int>());
    while (character.LevelUp(rules))
    {
    }

    // Health last, because levelling up changed it
    character.SetMaxHealth(data.at("maxHealth").get<int>());
    character.SetHealth(data.at("health").get<int>());
}

// Makes one player character, for a campaign file and for a file with only a character
static std::unique_ptr<PlayerCharacter> LoadPlayerCharacter(const json& data, const Ruleset& rules)
{
    auto player = CharacterFactory::CreatePlayerCharacter(ParseEnum<CharacterRace>(data.at("race"), "race"),
                                                          ParseEnum<CharacterClass>(data.at("class"), "class"),
                                                          rules);
    LoadCharacterBase(*player, data, rules);
    player->SetBackstory(data.at("backstory").get<std::string>());
    player->SetInspiration(data.at("inspiration").get<bool>());
    player->SetHasStats(data.value("hasStats", true));
    player->SetStatPoints(data.value("statPoints", 0));
    const json usedAbilities = data.value("usedAbilities", json::object());   // has to outlive the loop
    for (const auto& [ability, uses] : usedAbilities.items())
        player->SetUses(ability, uses.get<int>());
    if (data.at("locked").get<bool>())
        player->Lock();   // last, because a locked character can't be changed
    return player;
}

// Gives an enemy or a place its drops. Files from before drops existed don't have the key.
template <typename T>
static void LoadDrops(T& target, const json& data, const Campaign& campaign)
{
    if (!data.contains("drops"))
        return;

    DropTable table;
    for (const json& drop : data.at("drops"))
    {
        const ItemID item = drop.at("item").get<int>();
        if (campaign.GetItem(item) == nullptr)
            throw std::runtime_error("A drop uses an item that doesn't exist: " + std::to_string(item));
        table.Add(item, drop.at("chance").get<int>());
    }
    target.SetDrops(table);
}

static void LoadQuests(Campaign& campaign, const json& data)
{
    for (const json& q : data)
    {
        Quest& quest = campaign.AddQuest(std::make_unique<Quest>(q.at("title").get<std::string>(),
                                                                 q.at("description").get<std::string>()));
        if (q.contains("status"))
            quest.SetStatus(ParseEnum<QuestStatus>(q.at("status"), "quest status"));
    }
}

// The characters of a loaded campaign, in the same order as the saved lists.
// The position numbers in the file (players, residents, ...) point into these lists.
struct LoadedCharacters
{
    std::vector<PlayerCharacter*> players;
    std::vector<NPC*> npcs;
    std::vector<Enemy*> enemies;
};

static void LoadGroups(Campaign& campaign, const json& data, const LoadedCharacters& loaded)
{
    for (const json& g : data)
    {
        EnemyGroup& group = campaign.AddGroup(std::make_unique<EnemyGroup>(g.at("name").get<std::string>()));
        for (const json& m : g.at("members"))
            group.SetAmount(PickFromList(loaded.enemies, m.at("enemy").get<int>(), "enemy"), m.at("amount").get<int>());
    }
}

static void LoadRecipes(Campaign& campaign, const json& data)
{
    std::vector<Recipe> recipes;
    for (const json& r : data)
    {
        Recipe recipe{r.at("result").get<ItemID>(), {}};
        for (const json& i : r.at("ingredients"))
            recipe.ingredients.push_back({i.at("item").get<ItemID>(), i.at("amount").get<int>()});
        recipes.push_back(recipe);
    }
    campaign.SetRecipes(recipes);
}

static void LoadTravelEvents(Campaign& campaign, const json& data)
{
    std::vector<TravelEvent> events;
    for (const json& e : data)
    {
        TravelEvent event{e.at("title").get<std::string>(), e.at("story").get<std::string>(),
                          ParseEnum<Skill>(e.at("skill"), "skill"), e.at("needed").get<int>(),
                          e.at("successText").get<std::string>(), ParseEnum<TravelResult>(e.at("success"), "travel result"),
                          e.at("failureText").get<std::string>(), ParseEnum<TravelResult>(e.at("failure"), "travel result")};
        if (e.contains("land"))
            event.land = ParseEnum<BiomeKind>(e.at("land"), "biome");
        events.push_back(event);
    }
    campaign.SetTravelEvents(events);
}

// What people tell about places, so when both exist
static void LoadTopics(Campaign& campaign, const json& data, const LoadedCharacters& loaded)
{
    for (std::size_t i = 0; i < data.size(); i++)
    {
        std::vector<Topic> topics;
        for (const json& t : data[i].value("topics", json::array()))
        {
            const int place = t.at("place").get<int>();
            Topic topic{t.at("question").get<std::string>(), t.at("answer").get<std::string>(),
                        place != -1 ? campaign.GetMap().GetPois().at(place).get() : nullptr};
            if (t.contains("skill"))
            {
                topic.skill = ParseEnum<Skill>(t.at("skill"), "skill");
                topic.needed = t.value("needed", topic.needed);
                topic.failure = t.value("failure", "");
            }
            topics.push_back(topic);
        }
        loaded.npcs[i]->SetTopics(topics);
    }
}

// The goals come last, because they point to characters, groups, items and places
static void LoadQuestGoals(Campaign& campaign, const json& data, const LoadedCharacters& loaded)
{
    for (std::size_t i = 0; i < data.size(); i++)
    {
        Quest& quest = *campaign.GetQuests()[i];
        const json& q = data[i];
        quest.SetMustReturn(q.value("mustReturn", false));
        std::vector<const Quest*> after;
        for (const json& number : q.value("after", json::array()))
            after.push_back(campaign.GetQuests().at(number.get<std::size_t>()).get());
        quest.SetAfter(after);
        quest.SetStartsByItself(q.value("startsByItself", false));
        quest.SetEnding(q.value("ending", ""));

        if (!q.contains("goal"))   // older files have at most one target
        {
            const int npc = q.value("targetNpc", -1);
            const int enemy = q.value("targetEnemy", -1);
            if (npc != -1)
                quest.SetTargets({&PickFromList(loaded.npcs, npc, "NPC")});
            else if (enemy != -1)
                quest.SetTargets({&PickFromList(loaded.enemies, enemy, "enemy")});
            continue;
        }

        switch (ParseEnum<QuestGoal>(q.at("goal"), "quest goal"))
        {
        case QuestGoal::PLAYERS_DECIDE:
            break;
        case QuestGoal::DEFEAT:
        {
            const int group = q.at("targetGroup").get<int>();
            if (group != -1)
            {
                quest.SetTargetGroup(campaign.GetGroups().at(group).get());
                break;
            }
            std::vector<const Character*> targets;
            for (const json& number : q.at("targetNpcs"))
                targets.push_back(&PickFromList(loaded.npcs, number.get<int>(), "NPC"));
            for (const json& number : q.at("targetEnemies"))
                targets.push_back(&PickFromList(loaded.enemies, number.get<int>(), "enemy"));
            quest.SetTargets(targets);
            break;
        }
        case QuestGoal::OBTAIN_ITEM:
            quest.SetItem(q.at("item").get<int>());
            if (campaign.GetItem(quest.GetItem()) == nullptr)
                throw std::runtime_error("A quest uses an item that doesn't exist");
            break;
        case QuestGoal::SEARCH_PLACE:
            quest.SetPlace(campaign.GetMap().GetPois().at(q.at("place").get<std::size_t>()).get());
            break;
        }
    }
}

static LoadedCharacters LoadCharacters(Campaign& campaign, const json& data)
{
    LoadedCharacters loaded;
    const Ruleset& rules = campaign.GetRuleset();

    for (const json& c : data.at("playerCharacters"))
    {
        loaded.players.push_back(&campaign.AddPlayerCharacter(LoadPlayerCharacter(c, rules)));
    }

    for (const json& c : data.at("npcs"))
    {
        NPC& npc = campaign.CreateNPC(ParseEnum<CharacterRace>(c.at("race"), "race"),
                                      ParseEnum<CharacterClass>(c.at("class"), "class"));
        LoadCharacterBase(npc, c, rules);
        npc.SetRole(c.at("role").get<std::string>());
        npc.SetGreeting(c.value("greeting", ""));
        npc.SetAttitude(ParseEnum<CharacterAttitude>(c.at("attitude"), "attitude"));
        npc.SetQuestGiver(c.at("questGiver").get<bool>());   // before the quests: only quest givers can have them

        const std::vector<std::unique_ptr<Quest>>& quests = campaign.GetQuests();
        for (const json& number : c.at("quests"))
        {
            const int index = number.get<int>();
            if (index < 0 || index >= static_cast<int>(quests.size()))
                throw std::runtime_error("Invalid quest number: " + std::to_string(index));
            npc.AddQuest(*quests[index]);
        }

        if (c.at("locked").get<bool>())
            npc.Lock();
        loaded.npcs.push_back(&npc);
    }

    for (const json& c : data.at("enemies"))
    {
        Enemy& enemy = campaign.CreateEnemy(ParseEnum<CharacterRace>(c.at("race"), "race"),
                                            ParseEnum<CharacterClass>(c.at("class"), "class"));
        LoadCharacterBase(enemy, c, rules);
        enemy.SetChallangeRating(c.at("challengeRating").get<float>());
        for (const json& type : c.at("immunities"))
            enemy.AddImmunity(ParseEnum<DamageTypes>(type, "damage type"));
        LoadDrops(enemy, c, campaign);
        loaded.enemies.push_back(&enemy);
    }

    return loaded;
}

static void LoadPlayers(Campaign& campaign, const json& data, const LoadedCharacters& loaded)
{
    for (const json& p : data)
    {
        auto player = std::make_unique<Player>();
        player->SetName(p.value("name", ""));
        const int number = p.at("character").get<int>();
        if (number != -1)   // -1 = this player has no character yet
            player->SetCharacter(PickFromList(loaded.players, number, "player character"));
        campaign.AddPlayer(std::move(player));
    }
}

static Coordinate LoadCoordinate(const json& data)
{
    return Coordinate{data.at("x").get<int>(), data.at("y").get<int>()};
}

// Where the players are. After the map, because they can be in a place.
static void LoadPlayerPositions(Campaign& campaign, const json& data)
{
    for (std::size_t i = 0; i < data.size(); i++)
    {
        Player& player = *campaign.GetPlayers().at(i);
        if (data[i].value("isLeader", false))
            campaign.SetLeader(player);
        if (!data[i].contains("position"))   // from before the group could split up
            continue;
        const int place = data[i].value("place", -1);
        player.MoveTo(LoadCoordinate(data[i].at("position")), place >= 0 ? campaign.GetMap().GetPois().at(place).get() : nullptr);
    }
}

static Area LoadArea(const json& data)
{
    return Area(LoadCoordinate(data.at("topleft")), LoadCoordinate(data.at("bottomright")));
}

static std::unique_ptr<Biome> LoadBiome(const json& data)
{
    const std::string name = data.at("name").get<std::string>();
    const Area area = LoadArea(data.at("area"));

    switch (ParseEnum<BiomeKind>(data.at("kind"), "biome"))
    {
    case BiomeKind::FOREST:
        return std::make_unique<Forest>(name, area, data.at("density").get<float>());
    case BiomeKind::MOUNTAINS:
        return std::make_unique<Mountains>(name, area, data.at("altitude").get<int>());
    case BiomeKind::CAVES:
        return std::make_unique<Caves>(name, area, data.at("depth").get<int>());
    case BiomeKind::JUNGLE:
        return std::make_unique<Jungle>(name, area, data.at("humidity").get<float>());
    case BiomeKind::DESERT:
        return std::make_unique<Desert>(name, area, data.at("dayTemperature").get<int>());
    case BiomeKind::SNOW:
        return std::make_unique<Snow>(name, area, data.at("snowDepth").get<int>());
    case BiomeKind::PLAINS:
        return std::make_unique<Plains>(name, area, data.at("roadCoverage").get<float>());
    case BiomeKind::SWAMP:
        return std::make_unique<Swamp>(name, area, data.at("waterLevel").get<float>());
    case BiomeKind::COAST:
        return std::make_unique<Coast>(name, area, data.at("tideRange").get<int>());
    case BiomeKind::VOLCANIC:
        return std::make_unique<Volcanic>(name, area, data.at("activity").get<float>());
    }
    throw std::runtime_error("Unknown biome");
}

// 'biomes' holds the loaded biomes in saved order, so a POI can find its biome by position
static std::unique_ptr<POI> LoadPoi(const json& data, const std::vector<Biome*>& biomes, const LoadedCharacters& loaded)
{
    const std::string name = data.at("name").get<std::string>();
    const Coordinate position = LoadCoordinate(data.at("position"));

    const int biomeNumber = data.at("biome").get<int>();
    const Biome* biome = nullptr;   // -1 = no biome
    if (biomeNumber != -1)
        biome = &PickFromList(biomes, biomeNumber, "biome");

    switch (ParseEnum<POIKind>(data.at("kind"), "POI"))
    {
    case POIKind::CITY:
        return std::make_unique<City>(name, position, biome, data.at("population").get<int>());
    case POIKind::CASTLE:
    {
        auto castle = std::make_unique<Castle>(name, position, biome, data.at("guardCount").get<int>());
        const int ruler = data.at("ruler").get<int>();
        if (ruler != -1)   // -1 = no ruler
            castle->SetRuler(&PickFromList(loaded.npcs, ruler, "NPC"));
        return castle;
    }
    case POIKind::DUNGEON:
        return std::make_unique<Dungeon>(name, position, biome, data.at("difficulty").get<int>());
    case POIKind::INTERIOR:   // LoadMap sets the parent, when every place exists
        if (data.at("type") == "Shop")   // from before shops were their own kind of place
            return std::make_unique<Shop>(name, position, biome);
        return std::make_unique<Interior>(name, position, nullptr, ParseEnum<InteriorKind>(data.at("type"), "interior"));
    case POIKind::SHOP:
        return std::make_unique<Shop>(name, position, biome);
    case POIKind::ENEMIES:
        return std::make_unique<EnemySpot>(name, position, biome);
    }
    throw std::runtime_error("Unknown POI");
}

static Puzzle LoadPuzzle(const json& data)
{
    Puzzle puzzle(ParseEnum<PuzzleKind>(data.at("kind"), "puzzle"));
    puzzle.SetStory(data.at("story").get<std::string>());
    puzzle.SetHint(data.at("hint").get<std::string>());
    puzzle.SetAnswers(data.at("answers").get<std::vector<std::string>>());
    puzzle.SetPieces(data.at("pieces").get<std::vector<std::string>>());
    puzzle.SetSize(data.at("size").get<int>());
    puzzle.SetPicture(data.at("picture").get<std::string>());
    puzzle.SetSolved(data.at("solved").get<bool>());
    return puzzle;
}

static void LoadMap(Campaign& campaign, const json& data, const LoadedCharacters& loaded)
{
    campaign.GetMap().SetMapImage(data.value("mapImage", ""));

    std::vector<Biome*> biomes;
    for (const json& b : data.at("biomes"))
    {
        Biome& biome = campaign.GetMap().AddBiome(LoadBiome(b));
        std::optional<float> travelCost, danger;
        if (b.contains("travelCost"))
            travelCost = b.at("travelCost").get<float>();
        if (b.contains("danger"))
            danger = b.at("danger").get<float>();
        biome.SetOwnKind(b.value("ownKind", ""), travelCost, danger);
        std::vector<Coordinate> outline;
        for (const json& point : b.value("outline", json::array()))
            outline.push_back(LoadCoordinate(point));
        if (!outline.empty())   // older files only have a rectangle
            biome.SetOutline(outline);
        biomes.push_back(&biome);
    }

    for (const json& r : data.value("roads", json::array()))
    {
        Road road;
        road.way = r.at("way").get<std::string>() == ToString(Way::MAIN_ROAD) ? Way::MAIN_ROAD : Way::DIRT_PATH;
        for (const json& point : r.at("points"))
            road.points.push_back(LoadCoordinate(point));
        campaign.GetMap().AddRoad(road);
    }

    for (const json& p : data.at("pois"))
    {
        POI& poi = campaign.GetMap().AddPoi(LoadPoi(p, biomes, loaded));
        LoadDrops(poi, p, campaign);
        if (p.contains("residents"))   // older files only have it for cities
        {
            for (const json& number : p.at("residents"))
                poi.AddResident(PickFromList(loaded.npcs, number.get<int>(), "NPC"));
        }
        poi.SetIcon(p.value("icon", ""));
        poi.SetMapImage(p.value("mapImage", ""));
        poi.SetDescription(p.value("description", ""));
        std::optional<bool> safeToRest;
        if (p.contains("safeToRest"))
            safeToRest = p.at("safeToRest").get<bool>();
        poi.SetOwnKind(p.value("ownKind", ""), safeToRest);
        for (const json& number : p.value("enemies", json::array()))
            poi.AddEnemy(PickFromList(loaded.enemies, number.get<int>(), "enemy"));
        for (const json& number : p.value("groups", json::array()))
            poi.AddGroup(*campaign.GetGroups().at(number.get<std::size_t>()));

        const std::string hidden = p.value("hiddenUntil", "");   // older files don't hide anything
        if (hidden == ToString(HiddenUntil::EXPLORED))
            poi.HideUntilExplored();
        else if (hidden == ToString(HiddenUntil::TOLD))
            poi.HideUntilTold();
        else if (hidden == ToString(HiddenUntil::QUEST))
            poi.HideUntilQuest(*campaign.GetQuests().at(p.at("revealQuest").get<std::size_t>()));
        else if (hidden == ToString(HiddenUntil::ITEM))
        {
            const ItemID item = p.at("revealItem").get<ItemID>();
            if (campaign.GetItem(item) == nullptr)
                throw std::runtime_error("The item that reveals " + poi.GetName() + " doesn't exist");
            poi.HideUntilItem(item);
        }
        poi.SetHinted(p.value("hinted", false));
        if (poi.GetKind() == POIKind::SHOP)
        {
            std::vector<Ware> wares;
            for (const json& w : p.value("wares", json::array()))
            {
                wares.push_back({w.at("item").get<ItemID>(), w.at("price").get<int>()});
                if (campaign.GetItem(wares.back().item) == nullptr)
                    throw std::runtime_error(poi.GetName() + " sells an item that doesn't exist");
            }
            static_cast<Shop&>(poi).SetWares(wares);
        }
        if (p.contains("puzzle"))
            poi.SetPuzzle(LoadPuzzle(p.at("puzzle")));
    }

    // Every place exists now, so they can be put inside each other
    const std::vector<std::unique_ptr<POI>>& pois = campaign.GetMap().GetPois();
    for (std::size_t i = 0; i < pois.size(); i++)
    {
        if (data.at("pois")[i].value("hiddenUntil", "") == ToString(HiddenUntil::PUZZLE))
        {
            pois[i]->HideUntilPuzzle(*pois.at(data.at("pois")[i].at("revealPlace").get<std::size_t>()));
            pois[i]->SetHinted(data.at("pois")[i].value("hinted", false));
        }
        const int parent = data.at("pois")[i].value("parent", -1);
        if (parent == -1)
            continue;
        for (const POI* outer = pois.at(parent).get(); outer != nullptr; outer = outer->GetParent())
        {
            if (outer == pois[i].get())
                throw std::runtime_error("A place can't lie inside itself: " + pois[i]->GetName());
        }
        if (!data.at("pois")[i].contains("mapImage"))
        {
            // Older files have no map of the inside, so its places go next to each other in rows of 5
            const int number = static_cast<int>(campaign.GetMap().GetPlacesInside(pois[parent].get()).size());
            pois[i]->MoveTo({150 + number % 5 * 175, 430 - number / 5 % 4 * 100}, nullptr);
        }
        pois[i]->SetParent(pois[parent].get());
    }
}

// Reads the JSON in a file, throws std::runtime_error if that isn't possible
static json ReadFile(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Can't open the file: " + path.string());

    try
    {
        return json::parse(file);
    }
    catch (const json::parse_error& error)
    {
        throw std::runtime_error(std::string("The file is not valid JSON: ") + error.what());
    }
}

// Reads a .cforge file. Throws std::runtime_error with a readable message if anything is wrong
// (file missing, not JSON, a key missing, an unknown name, a value the game doesn't accept).
std::unique_ptr<Campaign> CForgeStorage::Load(const std::filesystem::path& path) const
{
    const json root = ReadFile(path);

    try
    {
        auto campaign = std::make_unique<Campaign>();
        campaign->SetName(root.at("name").get<std::string>());
        campaign->SetDescription(root.at("desc").get<std::string>());
        campaign->SetPrologue(root.value("prologue", ""));
        campaign->SetPrologueVideo(root.value("prologueVideo", ""));
        campaign->SetCustom(root.value("custom", false));

        // value() uses the second value if the key is missing, so older files still open
        campaign->SetPlayerLimits(root.value("minPlayers", 1), root.value("maxPlayers", 4));
        campaign->SetStatPoints(root.value("statPoints", 27));
        campaign->SetPointsPerLevel(root.value("pointsPerLevel", 0));
        if (root.contains("statMethod"))
            campaign->SetStatMethod(ParseEnum<StatMethod>(root.at("statMethod"), "stat method"));

        // Only one ruleset exists for now
        const std::string ruleset = root.at("ruleset").get<std::string>();
        if (!root.contains("rules") && ruleset != DnD5eRuleset().GetName())
            throw std::runtime_error("Unknown ruleset: " + ruleset);
        if (root.contains("rules"))
            campaign->SetRuleset(std::make_unique<CustomRuleset>(LoadRules(root.at("rules"), ruleset)));
        else
            campaign->SetRuleset(std::make_unique<DnD5eRuleset>());

        // Order matters: items, quests and characters first, because the rest refers to them
        if (root.contains("items"))   // files from before campaign items existed don't have it
        {
            for (const json& item : root.at("items"))
                campaign->AddItem(LoadItem(item));
        }
        if (root.contains("startingItems"))
        {
            for (const json& id : root.at("startingItems"))
                campaign->AddStartingItem(id.get<int>());
        }
        LoadQuests(*campaign, root.at("quests"));
        const int mainQuest = root.value("mainQuest", -1);
        if (mainQuest != -1)
            campaign->SetMainQuest(campaign->GetQuests().at(mainQuest).get());
        const LoadedCharacters loaded = LoadCharacters(*campaign, root.at("characters"));
        LoadGroups(*campaign, root.value("groups", json::array()), loaded);
        LoadPlayers(*campaign, root.at("players"), loaded);
        LoadMap(*campaign, root.at("map"), loaded);
        LoadTopics(*campaign, root.at("characters").at("npcs"), loaded);
        LoadPlayerPositions(*campaign, root.at("players"));
        LoadTravelEvents(*campaign, root.value("travelEvents", json::array()));
        LoadRecipes(*campaign, root.value("recipes", json::array()));
        campaign->PassTime(std::max(0, root.value("hours", campaign->GetHours()) - campaign->GetHours()));
        campaign->AddGold(std::max(0, root.value("gold", campaign->GetGold())) - campaign->GetGold());
        if (root.contains("party"))
            campaign->SetPartyPosition(LoadCoordinate(root.at("party")));
        LoadQuestGoals(*campaign, root.at("quests"), loaded);

        return campaign;
    }
    // Vereiste 48: useful exception handling
    // Een beschadigd of met de hand aangepast savebestand geeft een exception. Die wordt omgezet in
    // een leesbare melding die het venster toont, in plaats van te crashen.
    catch (const json::exception& error)
    {
        throw std::runtime_error(std::string("The save file is damaged: ") + error.what());
    }
    catch (const std::logic_error& error)
    {
        // The game's own checks (empty name, negative age, ...) refused a saved value
        throw std::runtime_error(std::string("The save file contains an invalid value: ") + error.what());
    }
}

std::string CForgeStorage::GetFormatName() const
{
    return ".cforge";
}

std::unique_ptr<PlayerCharacter> CForgeStorage::LoadCharacter(const std::filesystem::path& path, const Ruleset& rules) const
{
    const json data = ReadFile(path);

    try
    {
        return LoadPlayerCharacter(data, rules);
    }
    catch (const json::exception& error)
    {
        throw std::runtime_error(std::string("The character file is damaged: ") + error.what());
    }
    catch (const std::logic_error& error)
    {
        throw std::runtime_error(std::string("The character file contains an invalid value: ") + error.what());
    }
}

} // namespace cforge
