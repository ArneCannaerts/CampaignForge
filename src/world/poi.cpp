#include "poi.h"
#include <algorithm>
#include <stdexcept>
#include "character/enemy.h"
#include "character/enemygroup.h"
#include "character/npc.h"

namespace cforge
{

POI::POI(const std::string& name, Coordinate position, const Biome* biome)
    : biome{biome}
    , position{position}
{
    SetName(name);
}

void POI::SetName(const std::string& n)
{
    if (n.empty())
        throw std::invalid_argument("A POI needs a name");

    name = n;
}

void POI::MoveTo(Coordinate p, const Biome* b)
{
    position = p;
    biome = b;
}

std::vector<Character*> POI::GetCharacters() const
{
    std::vector<Character*> all(residents.begin(), residents.end());
    all.insert(all.end(), enemies.begin(), enemies.end());
    return all;
}

const std::string& POI::GetName() const
{
    return name;
}

Coordinate POI::GetCoordinates() const
{
    return position;
}

const Biome* POI::GetBiome() const
{
    return parent != nullptr ? parent->GetBiome() : biome;
}

void POI::SetDrops(const DropTable& d)
{
    drops = d;
}

const DropTable& POI::GetDrops() const
{
    return drops;
}

void POI::AddResident(NPC& npc)
{
    if (std::find(residents.begin(), residents.end(), &npc) == residents.end())
        residents.push_back(&npc);
}

void POI::RemoveResident(const NPC& npc)
{
    residents.erase(std::remove(residents.begin(), residents.end(), &npc), residents.end());
}

const std::vector<NPC*>& POI::GetResidents() const
{
    return residents;
}

bool POI::RefersTo(const Character& character) const
{
    return std::find(residents.begin(), residents.end(), &character) != residents.end()
           || std::find(enemies.begin(), enemies.end(), &character) != enemies.end();
}

void POI::SetParent(const POI* p)
{
    parent = p;
}

const POI* POI::GetParent() const
{
    return parent;
}

void POI::SetIcon(const std::string& i)
{
    icon = i;
}

const std::string& POI::GetIcon() const
{
    return icon;
}

void POI::SetMapImage(const std::string& image)
{
    mapImage = image;
}

const std::string& POI::GetMapImage() const
{
    return mapImage;
}

void POI::AddEnemy(Enemy& enemy)
{
    if (std::find(enemies.begin(), enemies.end(), &enemy) == enemies.end())
        enemies.push_back(&enemy);
}

void POI::RemoveEnemy(const Enemy& enemy)
{
    enemies.erase(std::remove(enemies.begin(), enemies.end(), &enemy), enemies.end());
}

const std::vector<Enemy*>& POI::GetEnemies() const
{
    return enemies;
}

void POI::AddGroup(const EnemyGroup& group)
{
    if (std::find(groups.begin(), groups.end(), &group) == groups.end())
        groups.push_back(&group);
}

void POI::RemoveGroup(const EnemyGroup& group)
{
    groups.erase(std::remove(groups.begin(), groups.end(), &group), groups.end());
}

const std::vector<const EnemyGroup*>& POI::GetGroups() const
{
    return groups;
}

int POI::CountEnemies() const
{
    int total = static_cast<int>(std::count_if(enemies.begin(), enemies.end(),
                                               [](const Enemy* enemy) { return enemy->IsAlive(); }));
    for (const EnemyGroup* group : groups)
        total += group->CountEnemies();
    return total;
}

void POI::SetDescription(const std::string& text)
{
    description = text;
}

const std::string& POI::GetDescription() const
{
    return description;
}

void POI::Reveal()
{
    hiddenUntil = HiddenUntil::VISIBLE;
    revealQuest = nullptr;
    revealItem = 0;
    revealPlace = nullptr;
    hinted = false;
}

void POI::HideUntilExplored()
{
    Reveal();   // forgets what it waited for before
    hiddenUntil = HiddenUntil::EXPLORED;
}

void POI::HideUntilQuest(const Quest& quest)
{
    Reveal();
    hiddenUntil = HiddenUntil::QUEST;
    revealQuest = &quest;
}

void POI::HideUntilItem(ItemID item)
{
    Reveal();
    hiddenUntil = HiddenUntil::ITEM;
    revealItem = item;
}

void POI::HideUntilPuzzle(const POI& place)
{
    Reveal();
    hiddenUntil = HiddenUntil::PUZZLE;
    revealPlace = &place;
}

void POI::HideUntilTold()
{
    Reveal();
    hiddenUntil = HiddenUntil::TOLD;
}

const POI* POI::GetRevealPlace() const
{
    return revealPlace;
}

void POI::SetPuzzle(const std::optional<Puzzle>& p)
{
    if (p)
        p->Check();
    puzzle = p;
}

const std::optional<Puzzle>& POI::GetPuzzle() const
{
    return puzzle;
}

void POI::SolvePuzzle()
{
    if (puzzle)
        puzzle->SetSolved(true);
}

HiddenUntil POI::GetHiddenUntil() const
{
    return hiddenUntil;
}

bool POI::IsHidden() const
{
    return hiddenUntil != HiddenUntil::VISIBLE;
}

const Quest* POI::GetRevealQuest() const
{
    return revealQuest;
}

ItemID POI::GetRevealItem() const
{
    return revealItem;
}

void POI::SetHinted(bool h)
{
    hinted = h;
}

bool POI::IsHinted() const
{
    return hinted;
}

void POI::SetOwnKind(const std::string& kindName, std::optional<bool> safeToRest)
{
    ownKindName = kindName;
    ownSafeToRest = safeToRest;
}

const std::string& POI::GetOwnKindName() const
{
    return ownKindName;
}

std::optional<bool> POI::GetOwnSafeToRest() const
{
    return ownSafeToRest;
}

bool POI::CanRestHere() const
{
    if (ownSafeToRest)
        return *ownSafeToRest && CountEnemies() == 0;
    return IsSafeToRest();
}

std::string POI::Summary() const
{
    if (ownKindName.empty())
        return Describe();
    std::string text = GetName() + ": " + ownKindName;
    if (GetParent() != nullptr)
        text += " in " + GetParent()->GetName();
    return text + ".";
}

} // namespace cforge
