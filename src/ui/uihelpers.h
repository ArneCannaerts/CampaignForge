#ifndef UIHELPERS_H
#define UIHELPERS_H

#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFont>
#include <QLabel>
#include <QLayout>
#include <QString>
#include <filesystem>
#include <string>

namespace cforge
{

// Small functions that more than one screen needs

// Qt works with QString, the rest of the program with std::string
// Vereiste 33: correct usage of inline function
// ToQt staat volledig in een header die door veel schermen ingesloten wordt. Zonder inline zou elk
// .cpp-bestand zijn eigen definitie maken en faalt de linker (multiple definition). Het is een
// kleine omzetting, dus geschikt voor inline.
inline QString ToQt(const std::string& text)
{
    return QString::fromStdString(text);
}

inline std::filesystem::path ToPath(const QString& path)
{
    return std::filesystem::path(path.toStdWString());
}

// The folder with saves and assets: the project, or the folder of the .exe on another computer
inline QString ProjectFolder()
{
    const QString project = PROJECT_FOLDER;   // CMakeLists.txt fills this in when the program is built
    return QDir(project).exists() ? project : QCoreApplication::applicationDirPath();
}

// In panel.cpp: a message with one button, and a yes/no question
void ShowError(QWidget* parent, const QString& text);
bool Confirm(QWidget* parent, const QString& question);

// The letters of titles, see theme.cpp
inline QFont TitleFont(int size)
{
    QFont font;
    font.setFamilies({"Cinzel", "Palatino Linotype", "DejaVu Serif"});
    font.setBold(true);
    font.setPointSize(size);
    return font;
}

// The big title at the top of a screen
inline QLabel* MakeTitle(const QString& text)
{
    QLabel* title = new QLabel(text);
    title->setTextFormat(Qt::PlainText);
    title->setFont(TitleFont(20));
    return title;
}

// Removes every widget from a row of buttons or portraits
inline void ClearRow(QLayout* row)
{
    while (QLayoutItem* item = row->takeAt(0))
    {
        if (item->widget() != nullptr)
        {
            item->widget()->hide();
            item->widget()->deleteLater();   // later, because it can be the button that was just clicked
        }
        delete item;
    }
}

// Windows doesn't allow these characters in a file name, so they become '_'
inline QString FileNameFor(QString name)
{
    for (const QChar c : QString("\\/:*?\"<>|"))
        name.replace(c, '_');
    return name;
}

// A dropdown with the values of an enum, from the first one up to and including 'last'
// Vereiste 34: useful template function or class
// MakeEnumBox maakt een keuzelijst voor eender welke enum (ras, klasse, soort plek, ...). Zonder
// template zou dezelfde code voor elke enum apart geschreven moeten worden.
template <typename E>
QComboBox* MakeEnumBox(E last)
{
    QComboBox* box = new QComboBox;
    for (int i = 0; i <= static_cast<int>(last); i++)
        box->addItem(ToQt(ToString(static_cast<E>(i))));
    return box;
}

// The enum value that is picked in such a dropdown
template <typename E>
E PickedEnum(const QComboBox* box)
{
    return static_cast<E>(box->currentIndex());
}

} // namespace cforge

#endif // UIHELPERS_H
