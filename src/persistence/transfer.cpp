#include "persistence/transfer.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <private/qzipreader_p.h>   // Qt's own zip classes, see CMakeLists.txt
#include <private/qzipwriter_p.h>
#include <functional>
#include <map>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>

namespace cforge
{

using json = nlohmann::json;

static json ReadJson(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error("Can't open the file: " + path.toStdString());
    const QByteArray bytes = file.readAll();
    json root = json::parse(bytes.constData(), bytes.constData() + bytes.size(), nullptr, false);
    if (!root.is_object())
        throw std::runtime_error("This is not a CampaignForge file.");
    return root;
}

static void Write(const QString& path, const QByteArray& bytes)
{
    QSaveFile file(path);   // the old file stays if writing fails
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        throw std::runtime_error("Could not write the file: " + path.toStdString());
}

// Calls 'use' for every text value, wherever it is in the file
static void ForEachText(json& value, const std::function<void(std::string&)>& use)
{
    if (value.is_string())
        use(value.get_ref<std::string&>());
    else if (value.is_structured())
    {
        for (json& child : value)
            ForEachText(child, use);
    }
}

// "uploads/<file>" or "maps/<file>" for a picture or video that somebody added, empty for anything
// else. Only the file name counts, so a file from somebody else can't write in other folders.
static QString OwnAsset(const QString& text)
{
    const QString folder = text.section('/', 0, 0);
    if ((folder != "uploads" && folder != "maps") || !text.contains('/'))
        return "";
    const QString name = QFileInfo(text).fileName();
    static const QStringList allowed = {"png", "jpg", "jpeg", "bmp", "gif", "mp4", "mov", "avi", "mkv", "webm", "wmv"};
    if (!allowed.contains(QFileInfo(name).suffix().toLower()))
        return "";
    // The painted maps of The Drowned Crown come with the game
    if (folder == "maps" && (name.startsWith("dc-") || name.startsWith("mosaic-") || name == "drowned-crown-world.jpg"))
        return "";
    return folder + "/" + name;
}

// "name.ext", "name (2).ext", ...
static QString Numbered(const QString& name, int number)
{
    const QFileInfo file(name);
    return number == 1 ? name : file.completeBaseName() + " (" + QString::number(number) + ")." + file.suffix();
}

void ExportFile(const QString& from, const QString& to, const QString& assets)
{
    json root = ReadJson(from);
    std::set<std::string> used;
    ForEachText(root, [&used](std::string& text) { used.insert(text); });

    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    QZipWriter zip(&buffer);
    const QFileInfo save(from);
    QFile file(from);
    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error("Can't open the file: " + from.toStdString());
    zip.addFile("saves/" + save.dir().dirName() + "/" + save.fileName(), file.readAll());
    for (const std::string& text : used)
    {
        const QString name = OwnAsset(QString::fromStdString(text));
        QFile asset(assets + "/" + name);
        if (!name.isEmpty() && asset.open(QIODevice::ReadOnly))   // a lost picture is left out
            zip.addFile("assets/" + name, asset.readAll());
    }
    zip.close();
    Write(to, buffer.data());
}

// The place of the campaign or character file inside the zip, empty if there is none
static QString SaveInZip(const QZipReader& zip)
{
    for (const QZipReader::FileInfo& entry : zip.fileInfoList())
    {
        if (entry.isFile && entry.filePath.startsWith("saves/")
            && (entry.filePath.endsWith(".cforge") || entry.filePath.endsWith(".cfchar")))
            return entry.filePath;
    }
    return "";
}

static bool IsZip(const QString& path)
{
    return path.endsWith(".zip", Qt::CaseInsensitive);
}

QString ReadExport(const QString& from, const QString& tempFolder)
{
    if (!IsZip(from))
        return from;
    const QZipReader zip(from);
    const QString save = SaveInZip(zip);
    if (save.isEmpty())
        throw std::runtime_error("This is not a CampaignForge export.");
    const QString target = tempFolder + "/" + QFileInfo(save).fileName();
    Write(target, zip.fileData(save));
    return target;
}

QString ImportFile(const QString& from, const QString& folder, const QString& assets, bool isCampaign)
{
    QString name = QFileInfo(from).fileName();
    json root;
    std::map<std::string, std::string> renamed;   // name in the file -> name on this computer
    if (!IsZip(from))
        root = ReadJson(from);
    else
    {
        const QZipReader zip(from);
        const QString save = SaveInZip(zip);
        const QByteArray bytes = zip.fileData(save);
        name = QFileInfo(save).fileName();
        root = json::parse(bytes.constData(), bytes.constData() + bytes.size(), nullptr, false);
        if (save.isEmpty() || !root.is_object())
            throw std::runtime_error("This is not a CampaignForge export.");

        for (const QZipReader::FileInfo& entry : zip.fileInfoList())
        {
            const QString asset = entry.filePath.startsWith("assets/") ? OwnAsset(entry.filePath.mid(7)) : "";
            if (!entry.isFile || asset.isEmpty())
                continue;
            const QByteArray data = zip.fileData(entry.filePath);
            const QString subfolder = asset.section('/', 0, 0);
            const QDir target(assets + "/" + subfolder);
            if (!target.mkpath("."))
                throw std::runtime_error("Could not make the folder: " + target.path().toStdString());
            for (int number = 1;; number++)
            {
                const QString numbered = Numbered(asset.section('/', 1), number);
                QFile existing(target.filePath(numbered));
                if (existing.exists() && !(existing.open(QIODevice::ReadOnly) && existing.readAll() == data))
                    continue;   // another picture has this name
                if (!existing.exists())
                    Write(target.filePath(numbered), data);
                renamed[asset.toStdString()] = (subfolder + "/" + numbered).toStdString();
                break;
            }
        }
    }
    ForEachText(root, [&renamed](std::string& text)
    {
        const auto found = renamed.find(text);
        if (found != renamed.end())
            text = found->second;
    });

    int number = 1;
    while (QFile::exists(folder + "/" + Numbered(name, number)))
        number++;
    if (isCampaign && number > 1)
        root["name"] = root.value("name", "") + " (" + std::to_string(number) + ")";   // to tell them apart
    const QString target = folder + "/" + Numbered(name, number);
    Write(target, QByteArray::fromStdString(root.dump(4)));
    return target;
}

} // namespace cforge
