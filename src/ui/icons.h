#ifndef ICONS_H
#define ICONS_H

#include <QIcon>
#include <QPushButton>
#include <QString>
#include <string>
#include <utility>
#include <vector>

namespace cforge
{

class Character;
class Item;
class POI;

// The picture of something. In this order: the icon that was chosen for it, the one with the same
// name in assets/icons ("Fire wand" is fire-wand.png), or the standard one of its kind.
QIcon IconFor(const Item& item);
QIcon IconFor(const Character& character);
QIcon IconFor(const POI& poi);
QIcon StandardIcon(const std::string& name);   // from assets/icons

// The name of the picture that belongs to a name: "Fire wand" becomes "fire-wand"
QString IconNameFor(const QString& name);

// Files that the creator chose go to assets/uploads. Returns "uploads/<file>", or an empty text if
// copying didn't work.
QString CopyToUploads(const QString& file);

// Lets you pick a picture on this computer and copies it to the uploads. Empty if it was cancelled or
// didn't work, then the reason was already shown.
QString UploadPicture(QWidget* parent);
QString PicturePath(const std::string& picture);   // the full path of "uploads/<file>", or of "maps/<file>" that comes with the program

// A button in a form that shows an icon. Clicking it lets you pick another one or upload your own.
class IconField : public QPushButton
{
    Q_OBJECT

public:
    // 'chosen' is the saved icon (may be empty), 'current' is what it looks like now.
    // 'choices' = the only built-in icons to pick from, each with its tooltip. Empty = all of them.
    IconField(const std::string& chosen, const QIcon& current, QWidget* parent = nullptr,
              const std::vector<std::pair<QString, QString>>& choices = {});

    std::string GetIconName() const;

private:
    void Pick();
    void Upload(QWidget* picker);

    QString name;
    std::vector<std::pair<QString, QString>> choices;   // icon name and tooltip
};

} // namespace cforge

#endif // ICONS_H
