#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class CampaignBuilderPage;
class CampaignListPage;
class PlayersPage;
class QLabel;
class QStackedWidget;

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
    QWidget* BuildWipPage();

    void ShowMenu();
    void ShowList(CampaignListPage* page);
    void ShowWip(const QString& text);   // for the parts that don't exist yet
    void EditTemplate(const QString& path);
    void PlayTemplate(const QString& path);

    Ui::MainWindow *ui;

    QStackedWidget* pages = nullptr;   // the window shows one page at a time
    QWidget* menuPage = nullptr;
    CampaignListPage* continuePage = nullptr;   // campaigns in saves/campaigns
    CampaignListPage* startPage = nullptr;      // templates to play
    CampaignListPage* editPage = nullptr;       // templates to edit
    PlayersPage* playersPage = nullptr;         // every player makes a character
    QWidget* choicePage = nullptr;
    CampaignBuilderPage* builderPage = nullptr;
    QWidget* wipPage = nullptr;
    QLabel* wipLabel = nullptr;
};
#endif // MAINWINDOW_H
