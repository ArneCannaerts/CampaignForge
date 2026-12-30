#ifndef POI_H
#define POI_H

#include "area.h"
#include "inventory/droptable.h"
#include "world/puzzle.h"
#include <optional>
#include <string>
#include <vector>

namespace cforge
{

class Biome;
class Character;
class Enemy;
class EnemyGroup;
class NPC;
class Quest;

// Vereiste 8: useful and correct abstract base class
// POI is abstract door Describe() en IsSafeToRest(). Elk soort plek (City, Castle, Dungeon)
// beschrijft zichzelf en bepaalt zelf of je er veilig kan rusten, dus een algemene POI bestaat
// niet.
// Which kind of point of interest this is, so a saved campaign knows which fields to write and
// which class to create again when loading.
enum class POIKind
{
    CITY,
    CASTLE,
    DUNGEON,
    INTERIOR,  // a place inside another place, such as an inn in a city
    ENEMIES,   // no building, only enemies that stand on the map
    SHOP       // where the players buy and sell, inside a place or out in the world
};

inline std::string ToString(POIKind value)
{
    switch (value)
    {
    case POIKind::CITY: return "City";
    case POIKind::CASTLE: return "Castle";
    case POIKind::DUNGEON: return "Dungeon";
    case POIKind::INTERIOR: return "Interior";
    case POIKind::ENEMIES: return "Enemies";
    case POIKind::SHOP: return "Shop";
    }
    return "Unknown";
}

// When this place appears on the map of the players
enum class HiddenUntil
{
    VISIBLE,    // it is there from the start, or it was revealed
    EXPLORED,   // they come close to it, or search the place that it lies in
    QUEST,      // they accept a quest
    ITEM,       // they have an item, such as a map of this area
    PUZZLE,     // they solve the puzzle in another place
    TOLD        // somebody who knows the way tells them, see Topic
};

inline std::string ToString(HiddenUntil value)
{
    switch (value)
    {
    case HiddenUntil::VISIBLE: return "Always on the map";
    case HiddenUntil::EXPLORED: return "Hidden until the players explore there";
    case HiddenUntil::QUEST: return "Hidden until they accept a quest";
    case HiddenUntil::ITEM: return "Hidden until they have an item or a map";
    case HiddenUntil::PUZZLE: return "Hidden until they solve a puzzle";
    case HiddenUntil::TOLD: return "Hidden until somebody tells them where it is";
    }
    return "Unknown";
}

class POI
{
public:

    virtual ~POI() = default;

    //poi specific
    virtual std::string Describe() const = 0;
    virtual bool IsSafeToRest() const = 0;
    virtual POIKind GetKind() const = 0;

    //getters
    const std::string& GetName() const;

    // Own kind of place of a custom campaign: its own name, and whether you can rest there
    void SetOwnKind(const std::string& kindName, std::optional<bool> safeToRest);
    const std::string& GetOwnKindName() const;   // empty = the normal kind
    std::optional<bool> GetOwnSafeToRest() const;
    bool CanRestHere() const;       // never while there are enemies
    std::string Summary() const;    // Describe(), or the own kind
    Coordinate GetCoordinates() const;   // on the map of the place it lies in, or on the map of the world
    const Biome* GetBiome() const;

    // The place that this one lies in (nullptr = it lies on the map itself)
    void SetParent(const POI* parent);
    const POI* GetParent() const;

    void SetIcon(const std::string& icon);   // see Item::SetIcon
    const std::string& GetIcon() const;

    // What the players see when they get here, written by the creator. May be empty.
    void SetDescription(const std::string& text);
    const std::string& GetDescription() const;

    // Every place has its own map with the places inside it. This is the picture of that map:
    // "uploads/<file>", or empty for the standard parchment.
    void SetMapImage(const std::string& image);
    const std::string& GetMapImage() const;

    // The players don't see a hidden place. The game calls Reveal as soon as they reached what it asks for.
    void HideUntilExplored();
    void HideUntilQuest(const Quest& quest);
    void HideUntilItem(ItemID item);
    void HideUntilPuzzle(const POI& place);   // the puzzle there, which can be a room next to this one
    void HideUntilTold();   // an NPC with a topic about this place
    void Reveal();
    HiddenUntil GetHiddenUntil() const;
    bool IsHidden() const;
    const Quest* GetRevealQuest() const;   // nullptr if it doesn't wait for a quest
    ItemID GetRevealItem() const;
    const POI* GetRevealPlace() const;     // nullptr if it doesn't wait for a puzzle
    // The players heard about something here, so their map shows a question mark
    void SetHinted(bool hinted);
    bool IsHinted() const;

    // At most one puzzle
    void SetPuzzle(const std::optional<Puzzle>& puzzle);   // throws if nobody could solve it
    const std::optional<Puzzle>& GetPuzzle() const;
    void SolvePuzzle();   // does nothing without a puzzle

    // Items that can be found here
    void SetDrops(const DropTable& drops);
    const DropTable& GetDrops() const;

    // The NPCs who live here. They are owned elsewhere; the place only refers to them.
    void AddResident(NPC& npc);
    void RemoveResident(const NPC& npc);
    const std::vector<NPC*>& GetResidents() const;

    // Enemies and groups are owned elsewhere too. The groups become real enemies when a campaign starts.
    void AddEnemy(Enemy& enemy);
    void RemoveEnemy(const Enemy& enemy);
    const std::vector<Enemy*>& GetEnemies() const;
    void AddGroup(const EnemyGroup& group);
    void RemoveGroup(const EnemyGroup& group);
    const std::vector<const EnemyGroup*>& GetGroups() const;

    std::vector<Character*> GetCharacters() const;   // the residents and the enemies

    void SetName(const std::string& name);
    void MoveTo(Coordinate position, const Biome* biome);   // the biome that lies there

    // True if this place refers to the character (a resident, ruler or enemy).
    // The campaign asks this before it removes a character.
    virtual bool RefersTo(const Character& character) const;

protected:
    POI(const std::string& name, Coordinate position, const Biome* biome);

    int CountEnemies() const;   // the living ones, and everyone in the groups

private:
    const POI* parent = nullptr;
    const Biome* biome = nullptr;
    std::string ownKindName;
    std::optional<bool> ownSafeToRest;
    Coordinate position;
    std::string name;
    std::string icon;
    std::string mapImage;
    std::string description;
    HiddenUntil hiddenUntil = HiddenUntil::VISIBLE;
    const Quest* revealQuest = nullptr;
    ItemID revealItem = 0;
    const POI* revealPlace = nullptr;
    std::optional<Puzzle> puzzle;
    bool hinted = false;
    DropTable drops;
    std::vector<NPC*> residents;
    std::vector<Enemy*> enemies;
    std::vector<const EnemyGroup*> groups;
};

} // namespace cforge

#endif // POI_H
