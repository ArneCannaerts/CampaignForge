#ifndef PLAYERSPAGE_H
#define PLAYERSPAGE_H

#include <QString>
#include <QWidget>
#include <memory>
#include <string>
#include <vector>

class QLabel;
class QListWidget;
class QPushButton;

namespace cforge
{

class Campaign;
class PlayerCharacter;

// The screen after "Start new campaign": every player creates or imports a character here.
// Starting saves the campaign to saves/campaigns, the template itself never changes.
class PlayersPage : public QWidget
{
    Q_OBJECT

public:
    PlayersPage(const QString& campaignsFolder, const QString& charactersFolder, QWidget* parent = nullptr);
    ~PlayersPage() override;   // in the cpp: the unique_ptrs need the full types

    void OpenTemplate(const QString& path);   // throws std::runtime_error if the file can't be read

signals:
    void Started(const QString& path);   // the campaign was saved to this file
    void BackClicked();

private:
    void ShowPlayers();
    void CreateCharacter();
    void GenerateCharacters();   // asks the names of the players and makes a character for each
    void ImportCharacter();
    void SaveCharacter();
    void Rename();
    void RemovePlayer();
    void Start();
    void Back();

    QString campaignsFolder;
    QString charactersFolder;
    std::unique_ptr<Campaign> campaign;

    // One character per player. They only move into the campaign when it starts, so a player can
    // still be removed here.
    struct NewPlayer
    {
        std::unique_ptr<PlayerCharacter> character;
        std::string name;   // of the person who plays, empty if it wasn't asked
    };
    std::vector<NewPlayer> characters;

    QLabel* title = nullptr;
    QLabel* mainQuest = nullptr;
    QLabel* count = nullptr;
    QListWidget* list = nullptr;
    QPushButton* createButton = nullptr;
    QPushButton* generateButton = nullptr;
    QPushButton* importButton = nullptr;
    QPushButton* startButton = nullptr;
};

} // namespace cforge

#endif // PLAYERSPAGE_H
