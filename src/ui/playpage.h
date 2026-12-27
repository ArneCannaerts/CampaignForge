#ifndef PLAYPAGE_H
#define PLAYPAGE_H

#include <QWidget>
#include <memory>
#include <vector>

class Campaign;
class Character;
class DropTable;
class PlayerCharacter;
class POI;
class Quest;
class QLabel;
class QListWidget;
class QPushButton;
class MapView;

// The screen where a campaign is played: the players, their quests and the places in the world.
// Everything that happens is saved right away, so there is no save button.
class PlayPage : public QWidget
{
    Q_OBJECT

public:
    explicit PlayPage(QWidget* parent = nullptr);
    ~PlayPage() override;   // in the cpp: the unique_ptr needs the full Campaign type

    void OpenCampaign(const QString& path);   // throws std::runtime_error if the file can't be read

signals:
    void BackClicked();

private:
    void Refresh();      // shows the campaign as it is now
    void ShowPlace();    // the details of the selected place
    void SaveAndRefresh();

    // What the players can do in the selected place
    void Fight();
    void Search();
    void Talk();
    void Rest();

    void OpenCharacter();
    void CompleteQuest();
    void FinishQuests();   // completes the quests whose target is defeated
    void Complete(Quest& quest);

    void TakeLoot(const DropTable& drops);   // rolls the drops, the players divide them
    std::vector<PlayerCharacter*> GetPlayers() const;
    POI* SelectedPlace() const;              // null if there is none
    std::vector<Character*> GetOpponents(const POI& place) const;   // everyone there who wants to fight
    std::vector<Quest*> GetShownQuests() const;                     // the main quest and the accepted ones

    std::unique_ptr<Campaign> campaign;
    QString path;

    QLabel* title = nullptr;
    QListWidget* players = nullptr;
    QListWidget* quests = nullptr;
    MapView* map = nullptr;
    int selectedPlace = 0;   // position in the list of places of the map
    QLabel* placeDetails = nullptr;
    QPushButton* fightButton = nullptr;
    QPushButton* searchButton = nullptr;
    QPushButton* talkButton = nullptr;
    QPushButton* restButton = nullptr;
};

#endif // PLAYPAGE_H
