#ifndef CAMPAIGNBUILDERPAGE_H
#define CAMPAIGNBUILDERPAGE_H

#include <QString>
#include <QWidget>
#include <memory>
#include <vector>

class Campaign;
class ListTab;
class MapView;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;

// The screen where you build a campaign. Create opens it empty, Edit opens it with a template.
// The tabs are in the order you need them, Previous and Next walk through them.
class CampaignBuilderPage : public QWidget
{
    Q_OBJECT

public:
    explicit CampaignBuilderPage(const QString& templatesFolder, QWidget* parent = nullptr);
    ~CampaignBuilderPage() override;   // in the cpp: the unique_ptr needs the full Campaign type

    void StartNew(bool custom);   // custom: you can also make your own items and enemies
    void OpenTemplate(const QString& path);   // throws std::runtime_error if the file can't be read

signals:
    void Saved();
    void BackClicked();

private:
    QWidget* BuildGeneralTab();
    QWidget* BuildPlayersTab();
    void AddListTabs();
    void AddMaps(ListTab* biomes, ListTab* places);
    void MapChanged();

    void ShowCampaign();        // puts everything of the campaign on the screen
    void ShowStep();            // the Previous and Next buttons for the current tab
    void RefreshTabs();         // the lists on all the tabs
    void ShowMainQuest();       // the dropdown with the quests
    void ShowStartingItems();   // the tick list with items for new characters
    void Save();
    void Back();

    QString templatesFolder;
    std::unique_ptr<Campaign> campaign;   // the campaign that is being built
    QString path;                         // its file, empty as long as it was never saved
    bool changed = false;                 // true if there is something to lose when you go back

    QLabel* title = nullptr;
    QTabWidget* tabs = nullptr;
    QLineEdit* nameField = nullptr;
    QPlainTextEdit* descriptionField = nullptr;
    QComboBox* mainQuestField = nullptr;
    QSpinBox* minPlayersField = nullptr;
    QSpinBox* maxPlayersField = nullptr;
    QComboBox* statMethodField = nullptr;
    QListWidget* startingItems = nullptr;
    std::vector<ListTab*> listTabs;
    MapView* biomeMap = nullptr;   // on the Biomes tab, to draw on
    MapView* placeMap = nullptr;   // on the Places tab
    QPushButton* previousButton = nullptr;
    QPushButton* nextButton = nullptr;
    QPushButton* saveButton = nullptr;
};

#endif // CAMPAIGNBUILDERPAGE_H
