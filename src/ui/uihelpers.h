#ifndef UIHELPERS_H
#define UIHELPERS_H

#include <QComboBox>
#include <QLabel>
#include <QMessageBox>
#include <QString>
#include <filesystem>
#include <string>

// Small functions that more than one screen needs

// Qt works with QString, the rest of the program with std::string
inline QString ToQt(const std::string& text)
{
    return QString::fromStdString(text);
}

inline std::filesystem::path ToPath(const QString& path)
{
    return std::filesystem::path(path.toStdWString());
}

inline void ShowError(QWidget* parent, const QString& text)
{
    QMessageBox::warning(parent, "CampaignForge", text);
}

// Asks a yes/no question
inline bool Confirm(QWidget* parent, const QString& question)
{
    return QMessageBox::question(parent, "CampaignForge", question) == QMessageBox::Yes;
}

// The big title at the top of a screen
inline QLabel* MakeTitle(const QString& text)
{
    QLabel* title = new QLabel(text);
    title->setTextFormat(Qt::PlainText);
    QFont font = title->font();
    font.setPointSize(20);
    title->setFont(font);
    return title;
}

// Windows doesn't allow these characters in a file name, so they become '_'
inline QString FileNameFor(QString name)
{
    for (const QChar c : QString("\\/:*?\"<>|"))
        name.replace(c, '_');
    return name;
}

// A dropdown with the values of an enum, from the first one up to and including 'last'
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

#endif // UIHELPERS_H
