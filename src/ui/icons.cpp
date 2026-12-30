#include "ui/icons.h"
#include "ui/panel.h"

#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QListWidget>
#include <QVBoxLayout>

#include "character/character.h"
#include "inventory/item.h"
#include "ui/uihelpers.h"
#include "world/interior.h"

namespace cforge
{

static const QString UPLOADS = "uploads/";
static const QString MAPS = "maps/";

QString IconNameFor(const QString& name)
{
    QString result = name.toLower().remove('\'');
    return result.replace(' ', '-');
}

QIcon StandardIcon(const std::string& name)
{
    return QIcon(":/icons/" + ToQt(name) + ".png");
}

QString PicturePath(const std::string& picture)
{
    // Only the file name counts, so a campaign from somebody else can't point to other folders
    return ProjectFolder() + "/assets/" + (ToQt(picture).startsWith(MAPS) ? MAPS : UPLOADS) + QFileInfo(ToQt(picture)).fileName();
}

QString CopyToUploads(const QString& file)
{
    const QFileInfo source(file);
    const QDir folder(ProjectFolder() + "/assets/" + UPLOADS);
    if (!folder.mkpath("."))
        return "";

    QString name = source.fileName();
    for (int number = 2; folder.exists(name); number++)   // never replace a file that something else uses
        name = source.completeBaseName() + " (" + QString::number(number) + ")." + source.suffix();
    return QFile::copy(file, folder.filePath(name)) ? UPLOADS + name : "";
}

QString UploadPicture(QWidget* parent)
{
    const QString file = QFileDialog::getOpenFileName(parent, "Choose a picture", "",
                                                      "Pictures (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (file.isEmpty())
        return "";
    if (QImageReader(file).read().isNull())   // really read it, because a huge picture can fail too
    {
        ShowError(parent, "This file is not a picture that can be shown, or it is too big.");
        return "";
    }
    const QString copy = CopyToUploads(file);
    if (copy.isEmpty())
        ShowError(parent, "The picture could not be copied to assets/uploads.");
    return copy;
}

// The chosen icon, or a null icon if there is none or the file is gone
static QIcon ChosenIcon(const std::string& icon)
{
    if (icon.empty())
        return QIcon();
    const QString path = ToQt(icon).startsWith(UPLOADS) ? PicturePath(icon) : ":/icons/" + ToQt(icon) + ".png";
    return QFile::exists(path) ? QIcon(path) : QIcon();
}

static QIcon FindIcon(const std::string& chosen, const std::string& name, const std::string& standard)
{
    const QIcon icon = ChosenIcon(chosen);
    if (!icon.isNull())
        return icon;
    const QString sameName = ":/icons/" + IconNameFor(ToQt(name)) + ".png";
    return QFile::exists(sameName) ? QIcon(sameName) : StandardIcon(standard);
}

QIcon IconFor(const Item& item)
{
    return FindIcon(item.GetIcon(), item.GetName(), IconNameFor(ToQt(ToString(item.GetType()))).toStdString());
}

QIcon IconFor(const Character& character)
{
    const CharacterInfo& info = character.GetInfo();
    return FindIcon(info.icon, info.name, character.IsEnemy() ? "enemy" : character.EarnsXp() ? "player" : "npc");
}

QIcon IconFor(const POI& poi)
{
    std::string kind = ToString(poi.GetKind());
    if (poi.GetKind() == POIKind::INTERIOR)
        kind = ToString(static_cast<const Interior&>(poi).GetType());
    else if (poi.GetKind() == POIKind::ENEMIES)
        kind = "enemy";
    return FindIcon(poi.GetIcon(), poi.GetName(), IconNameFor(ToQt(kind)).toStdString());
}

// ---- Picking an icon ----

IconField::IconField(const std::string& chosen, const QIcon& current, QWidget* parent,
                     const std::vector<std::pair<QString, QString>>& choices)
    : QPushButton(current, "Change", parent), name(ToQt(chosen)), choices(choices)
{
    setIconSize({40, 40});
    setAutoDefault(false);
    connect(this, &QPushButton::clicked, this, &IconField::Pick);
}

std::string IconField::GetIconName() const
{
    return name.toStdString();
}

void IconField::Pick()
{
    Panel picker("Pick an icon", this);
    picker.resize(560, 480);

    QListWidget* icons = new QListWidget;
    icons->setViewMode(QListView::IconMode);
    icons->setResizeMode(QListView::Adjust);
    icons->setMovement(QListView::Static);
    icons->setIconSize({56, 56});
    std::vector<std::pair<QString, QString>> shown = choices;
    if (shown.empty())
    {
        for (const QString& file : QDir(":/icons").entryList({"*.png"}, QDir::Files, QDir::Name))
            shown.push_back({file.chopped(4), file.chopped(4)});
    }
    for (const auto& [icon, tip] : shown)
    {
        QListWidgetItem* row = new QListWidgetItem(QIcon(":/icons/" + icon + ".png"), "", icons);
        row->setToolTip(tip);
        row->setData(Qt::UserRole, icon);
    }
    connect(icons, &QListWidget::itemClicked, &picker, [&](QListWidgetItem* row)
    {
        name = row->data(Qt::UserRole).toString();
        setIcon(row->icon());
        picker.accept();
    });

    QPushButton* upload = new QPushButton("Upload your own");
    QPushButton* cancel = new QPushButton("Cancel");
    upload->setAutoDefault(false);
    connect(upload, &QPushButton::clicked, &picker, [&]() { Upload(&picker); });
    connect(cancel, &QPushButton::clicked, &picker, &QDialog::reject);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(upload);
    buttons->addStretch();
    buttons->addWidget(cancel);

    QVBoxLayout* layout = new QVBoxLayout(&picker);
    layout->addWidget(icons);
    layout->addLayout(buttons);
    picker.exec();
}

void IconField::Upload(QWidget* picker)
{
    const QString copy = UploadPicture(picker);
    if (copy.isEmpty())
        return;
    name = copy;
    setIcon(QIcon(PicturePath(copy.toStdString())));
    static_cast<QDialog*>(picker)->accept();
}

} // namespace cforge
