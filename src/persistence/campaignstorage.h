#ifndef CAMPAIGNSTORAGE_H
#define CAMPAIGNSTORAGE_H

#include <filesystem>
#include <memory>
#include <string>

namespace cforge
{

class Campaign;

// Vereiste 8: useful and correct abstract base class
// CampaignStorage is het contract voor het bewaren van een campaign: elk bestandsformaat (nu
// .cforge, later misschien iets anders) moet Save, Load en GetFormatName zelf invullen. Een
// algemene "CampaignStorage" die zelf iets bewaart bestaat niet.
class CampaignStorage
{
public:
    // Vereiste 10: no mistake in object-oriented programming
    // Virtuele destructor: een storage wordt gebruikt via een CampaignStorage-pointer.
    virtual ~CampaignStorage() = default;

    // Writes the campaign to the file; false if it could not be written.
    virtual bool Save(const Campaign& campaign, const std::filesystem::path& path) const = 0;

    // Reads a campaign from the file. Throws std::runtime_error with a readable message when the
    // file is missing, unreadable or not a valid campaign file.
    virtual std::unique_ptr<Campaign> Load(const std::filesystem::path& path) const = 0;

    virtual std::string GetFormatName() const = 0;   // e.g. ".cforge"
};

} // namespace cforge

#endif // CAMPAIGNSTORAGE_H
