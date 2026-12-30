#ifndef TRANSFER_H
#define TRANSFER_H

#include <QString>

namespace cforge
{

// Sharing campaigns, playthroughs and characters. An export is a zip with the same folders as the
// project (saves/..., assets/uploads, assets/maps), so it can also be unzipped straight into the
// project folder. 'assets' is the assets folder. All functions throw std::runtime_error with a
// readable message.

// 'from' is a file in saves/templates, saves/campaigns or saves/characters. The pictures and videos
// it uses go along, except those that come with the game.
void ExportFile(const QString& from, const QString& to, const QString& assets);

// The campaign or character file of an export, unpacked in 'tempFolder' so it can be checked before
// it is imported. A file that is not a zip is returned as it is.
QString ReadExport(const QString& from, const QString& tempFolder);

// Puts the file in 'folder' and its pictures in 'assets' without replacing anything, and returns where
// the file ended up. 'isCampaign': a campaign with a number behind its file name gets it too.
QString ImportFile(const QString& from, const QString& folder, const QString& assets, bool isCampaign);

} // namespace cforge

#endif // TRANSFER_H
