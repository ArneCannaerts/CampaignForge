#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <functional>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE
class QStackedWidget;

namespace cforge
{

class CampaignBuilderPage;
class CampaignListPage;
class CharactersPage;
class PlayersPage;
class PlayPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    // The saves folder in the project, or next to the program if the project isn't on this computer
    QString SavesFolder() const;
    void CreateSaveFolders();   // makes campaigns, templates and characters inside it

    // Each of these builds one page of the stack
    QWidget* BuildMenuPage();
    QWidget* BuildChoicePage();   // standard or custom campaign

    void ShowMenu();
    void ShowList(CampaignListPage* page);
    void CreateTemplate(bool custom);
    void EditTemplate(const QString& path);
    void PlayTemplate(const QString& path);
    void PlayCampaign(const QString& path);

    // Shows the page if 'open' could read the file, otherwise shows what is wrong
    void OpenPage(QWidget* page, const std::function<void()>& open);

    Ui::MainWindow *ui;

    QStackedWidget* pages = nullptr;   // the window shows one page at a time
    QWidget* menuPage = nullptr;
    CampaignListPage* continuePage = nullptr;   // campaigns in saves/campaigns
    CampaignListPage* startPage = nullptr;      // templates to play
    CampaignListPage* editPage = nullptr;       // templates to edit
    PlayersPage* playersPage = nullptr;         // every player makes a character
    PlayPage* playPage = nullptr;               // playing a campaign
    QWidget* choicePage = nullptr;
    CampaignBuilderPage* builderPage = nullptr;
    CharactersPage* charactersPage = nullptr;   // the characters in saves/characters
};

} // namespace cforge

#endif // MAINWINDOW_H
