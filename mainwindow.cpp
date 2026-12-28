#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDir>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <stdexcept>

#include "ui/campaignbuilderpage.h"
#include "ui/campaignlistpage.h"
#include "ui/playerspage.h"
#include "ui/playpage.h"
#include "ui/uihelpers.h"

namespace cforge
{

// A page with a title and buttons under each other, used by the menu and the standard/custom choice
static QWidget* BuildButtonPage(const QString& title, const QList<QPushButton*>& buttons)
{
    QWidget* page = new QWidget;
    page->setObjectName("inn");   // the theme gives it the inn as background
    page->setAttribute(Qt::WA_StyledBackground);
    QVBoxLayout* layout = new QVBoxLayout(page);

    QLabel* label = new QLabel(title);
    label->setAlignment(Qt::AlignCenter);
    QFont font = label->font();
    font.setPointSize(28);
    label->setFont(font);

    layout->addStretch();
    layout->addWidget(label);
    layout->addSpacing(20);
    for (QPushButton* button : buttons)
    {
        button->setObjectName("sign");
        button->setFixedWidth(300);
        layout->addWidget(button, 0, Qt::AlignCenter);
    }
    layout->addStretch();

    return page;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("CampaignForge");
    menuBar()->hide();   // both are empty and would cover the background
    statusBar()->hide();
    resize(1280, 800);
    setMinimumSize(1024, 700);   // smaller, and the game screen does not fit any more

    CreateSaveFolders();
    const QString campaigns = SavesFolder() + "/campaigns";
    const QString templates = SavesFolder() + "/templates";

    menuPage = BuildMenuPage();
    continuePage = new CampaignListPage("Continue campaign", campaigns, "Continue");
    startPage = new CampaignListPage("Start new campaign", templates, "Play");
    editPage = new CampaignListPage("Edit campaign", templates, "Edit");
    playersPage = new PlayersPage(campaigns, SavesFolder() + "/characters");
    playPage = new PlayPage;
    choicePage = BuildChoicePage();
    builderPage = new CampaignBuilderPage(templates);

    pages = new QStackedWidget(this);
    pages->setObjectName("pages");
    pages->addWidget(menuPage);   // the first page is the one you see at startup
    pages->addWidget(continuePage);
    pages->addWidget(startPage);
    pages->addWidget(editPage);
    pages->addWidget(playersPage);
    pages->addWidget(playPage);
    pages->addWidget(choicePage);
    pages->addWidget(builderPage);
    setCentralWidget(pages);

    // The pages only tell what was clicked, the window decides which page comes next
    connect(continuePage, &CampaignListPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(startPage, &CampaignListPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(editPage, &CampaignListPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(playersPage, &PlayersPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(playPage, &PlayPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(builderPage, &CampaignBuilderPage::BackClicked, this, &MainWindow::ShowMenu);

    connect(continuePage, &CampaignListPage::CampaignChosen, this, &MainWindow::PlayCampaign);
    connect(startPage, &CampaignListPage::CampaignChosen, this, &MainWindow::PlayTemplate);
    connect(playersPage, &PlayersPage::Started, this, [this](const QString& path)
    {
        OpenPage(playPage, [&]() { playPage->OpenCampaign(path); });
        if (pages->currentWidget() == playPage)
            playPage->StartCampaign();
    });
    connect(editPage, &CampaignListPage::CampaignChosen, this, &MainWindow::EditTemplate);
    connect(builderPage, &CampaignBuilderPage::Saved, this, [this]() { ShowList(editPage); });
}

MainWindow::~MainWindow()
{
    delete ui;
}

QString MainWindow::SavesFolder() const
{
    return ProjectFolder() + "/saves";
}

void MainWindow::CreateSaveFolders()
{
    // mkpath makes every missing folder and does nothing if it already exists
    const QDir saves(SavesFolder());

    if (!saves.mkpath("campaigns") || !saves.mkpath("templates") || !saves.mkpath("characters"))
        QMessageBox::warning(this, "CampaignForge", "Could not create the folder " + saves.path());
}

QWidget* MainWindow::BuildMenuPage()
{
    QPushButton* continueButton = new QPushButton("Continue campaign");
    QPushButton* startButton = new QPushButton("Start new campaign");
    QPushButton* editButton = new QPushButton("Edit campaign");
    QPushButton* createButton = new QPushButton("Create campaign");
    QPushButton* quitButton = new QPushButton("Quit");

    connect(continueButton, &QPushButton::clicked, this, [this]() { ShowList(continuePage); });
    connect(startButton, &QPushButton::clicked, this, [this]() { ShowList(startPage); });
    connect(editButton, &QPushButton::clicked, this, [this]() { ShowList(editPage); });
    connect(createButton, &QPushButton::clicked, this, [this]() { pages->setCurrentWidget(choicePage); });
    connect(quitButton, &QPushButton::clicked, this, &QWidget::close);

    return BuildButtonPage("CampaignForge", {continueButton, startButton, editButton, createButton, quitButton});
}

QWidget* MainWindow::BuildChoicePage()
{
    QPushButton* standard = new QPushButton("Standard");
    QPushButton* custom = new QPushButton("Custom");
    QPushButton* back = new QPushButton("Back to menu");

    connect(standard, &QPushButton::clicked, this, [this]() { CreateTemplate(false); });
    connect(custom, &QPushButton::clicked, this, [this]() { CreateTemplate(true); });
    connect(back, &QPushButton::clicked, this, &MainWindow::ShowMenu);

    return BuildButtonPage("Create campaign", {standard, custom, back});
}

void MainWindow::ShowMenu()
{
    pages->setCurrentWidget(menuPage);
}

void MainWindow::ShowList(CampaignListPage* page)
{
    page->Refresh();   // files may have been added or changed since last time
    pages->setCurrentWidget(page);
}

void MainWindow::CreateTemplate(bool custom)
{
    builderPage->StartNew(custom);
    pages->setCurrentWidget(builderPage);
}

void MainWindow::EditTemplate(const QString& path)
{
    OpenPage(builderPage, [&]() { builderPage->OpenTemplate(path); });
}

void MainWindow::PlayTemplate(const QString& path)
{
    OpenPage(playersPage, [&]() { playersPage->OpenTemplate(path); });
}

void MainWindow::PlayCampaign(const QString& path)
{
    OpenPage(playPage, [&]() { playPage->OpenCampaign(path); });
    if (pages->currentWidget() == playPage)   // the file could be opened
        playPage->StartRound();
}

void MainWindow::OpenPage(QWidget* page, const std::function<void()>& open)
{
    try
    {
        open();
    }
    catch (const std::runtime_error& error)   // the file was changed or removed in the meantime
    {
        ShowError(this, QString::fromStdString(error.what()));
        return;
    }
    pages->setCurrentWidget(page);
}

} // namespace cforge
