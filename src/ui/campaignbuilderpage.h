#ifndef CAMPAIGNBUILDERPAGE_H
#define CAMPAIGNBUILDERPAGE_H

#include <QString>
#include <QWidget>
#include <memory>
#include <vector>

class Campaign;
class Character;
class ListTab;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;

// The screen where you build a campaign. Create opens it empty, Edit opens it with a template.
// Every kind of thing in the campaign has its own tab.
class CampaignBuilderPage : public QWidget
{
    Q_OBJECT

public:
    explicit CampaignBuilderPage(const QString& templatesFolder, QWidget* parent = nullptr);
    ~CampaignBuilderPage() override;   // in the cpp: the unique_ptr needs the full Campaign type

    void StartNew();
    void OpenTemplate(const QString& path);   // throws std::runtime_error if the file can't be read

signals:
    void Saved();
    void BackClicked();

private:
    QWidget* BuildGeneralTab();
    QWidget* BuildPlayersTab();
    void AddListTabs();

    // The enemies of the campaign, or the NPCs
    std::vector<Character*> GetCharacters(bool enemies) const;

    void ShowCampaign();        // puts everything of the campaign on the screen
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
    QSpinBox* minPlayersField = nullptr;
    QSpinBox* maxPlayersField = nullptr;
    QComboBox* statMethodField = nullptr;
    QListWidget* startingItems = nullptr;
    std::vector<ListTab*> listTabs;
    QPushButton* saveButton = nullptr;
};

#endif // CAMPAIGNBUILDERPAGE_H
