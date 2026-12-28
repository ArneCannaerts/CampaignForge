#ifndef CFORGESTORAGE_H
#define CFORGESTORAGE_H

#include "campaignstorage.h"

namespace cforge
{

class PlayerCharacter;
class Ruleset;

// Vereiste 4: useful and correct inheritance (explain why)
// CForgeStorage erft van CampaignStorage en vult het contract in voor het .cforge formaat (een
// JSON-bestand). Het formaat is hier afgesloten: de rest van het programma kent enkel
// CampaignStorage.
class CForgeStorage final : public CampaignStorage
{
public:
    // Vereiste 39: at least 4 useful const references for functions
    // Opslaan leest de campaign en het pad enkel. Een Campaign kan niet gekopieerd worden en mag
    // door Save() niet veranderen.
    bool Save(const Campaign& campaign, const std::filesystem::path& path) const override;
    std::unique_ptr<Campaign> Load(const std::filesystem::path& path) const override;
    std::string GetFormatName() const override;   // ".cforge"

    // One player character in its own file, so it can be used in another campaign
    bool SaveCharacter(const PlayerCharacter& character, const std::filesystem::path& path) const;
    std::unique_ptr<PlayerCharacter> LoadCharacter(const std::filesystem::path& path, const Ruleset& rules) const;
};

} // namespace cforge

#endif // CFORGESTORAGE_H
