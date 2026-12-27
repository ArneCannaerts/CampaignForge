#ifndef CFORGESTORAGE_H
#define CFORGESTORAGE_H

#include "campaignstorage.h"

// Vereiste 4: useful and correct inheritance (explain why)
// CForgeStorage erft van CampaignStorage en vult het contract in voor het .cforge formaat (een
// JSON-bestand). Het formaat is hier afgesloten: de rest van het programma kent enkel
// CampaignStorage.
class CForgeStorage final : public CampaignStorage
{
public:
    bool Save(const Campaign& campaign, const std::filesystem::path& path) const override;
    std::unique_ptr<Campaign> Load(const std::filesystem::path& path) const override;
    std::string GetFormatName() const override;   // ".cforge"
};

#endif // CFORGESTORAGE_H
