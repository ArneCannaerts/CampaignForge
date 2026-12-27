#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDir>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <stdexcept>

#include "ui/campaignbuilderpage.h"
#include "ui/campaignlistpage.h"
#include "ui/playerspage.h"

// A page with a title and buttons under each other, used by the menu and the standard/custom choice
static QWidget* BuildButtonPage(const QString& title, const QList<QPushButton*>& buttons)
{
    QWidget* page = new QWidget;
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
        button->setFixedWidth(260);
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

    CreateSaveFolders();
    const QString campaigns = SavesFolder() + "/campaigns";
    const QString templates = SavesFolder() + "/templates";

    menuPage = BuildMenuPage();
    continuePage = new CampaignListPage("Continue campaign", campaigns, "Continue");
    startPage = new CampaignListPage("Start new campaign", templates, "Play");
    editPage = new CampaignListPage("Edit campaign", templates, "Edit");
    playersPage = new PlayersPage(campaigns, SavesFolder() + "/characters");
    choicePage = BuildChoicePage();
    builderPage = new CampaignBuilderPage(templates);
    wipPage = BuildWipPage();

    pages = new QStackedWidget(this);
    pages->addWidget(menuPage);   // the first page is the one you see at startup
    pages->addWidget(continuePage);
    pages->addWidget(startPage);
    pages->addWidget(editPage);
    pages->addWidget(playersPage);
    pages->addWidget(choicePage);
    pages->addWidget(builderPage);
    pages->addWidget(wipPage);
    setCentralWidget(pages);

    // The pages only tell what was clicked, the window decides which page comes next
    connect(continuePage, &CampaignListPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(startPage, &CampaignListPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(editPage, &CampaignListPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(playersPage, &PlayersPage::BackClicked, this, &MainWindow::ShowMenu);
    connect(builderPage, &CampaignBuilderPage::BackClicked, this, &MainWindow::ShowMenu);

    connect(continuePage, &CampaignListPage::CampaignChosen, this, [this]() { ShowWip("Playing a campaign"); });
    connect(startPage, &CampaignListPage::CampaignChosen, this, &MainWindow::PlayTemplate);
    connect(playersPage, &PlayersPage::Started, this, [this]() { ShowWip("The campaign was saved. Playing a campaign"); });
    connect(editPage, &CampaignListPage::CampaignChosen, this, &MainWindow::EditTemplate);
    connect(builderPage, &CampaignBuilderPage::Saved, this, [this]() { ShowList(editPage); });
}

MainWindow::~MainWindow()
{
    delete ui;
}

QString MainWindow::SavesFolder() const
{
    // CMakeLists.txt fills in PROJECT_FOLDER when the program is built
    const QString project = PROJECT_FOLDER;
    if (QDir(project).exists())
        return project + "/saves";

    return QCoreApplication::applicationDirPath() + "/saves";   // the folder of the .exe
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

    connect(standard, &QPushButton::clicked, this, [this]()
    {
        builderPage->StartNew();
        pages->setCurrentWidget(builderPage);
    });
    connect(custom, &QPushButton::clicked, this, [this]() { ShowWip("Custom campaigns"); });
    connect(back, &QPushButton::clicked, this, &MainWindow::ShowMenu);

    return BuildButtonPage("Create campaign", {standard, custom, back});
}

QWidget* MainWindow::BuildWipPage()
{
    wipLabel = new QLabel;
    wipLabel->setAlignment(Qt::AlignCenter);

    QPushButton* back = new QPushButton("Back to menu");
    back->setFixedWidth(260);
    connect(back, &QPushButton::clicked, this, &MainWindow::ShowMenu);

    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->addStretch();
    layout->addWidget(wipLabel);
    layout->addWidget(back, 0, Qt::AlignCenter);
    layout->addStretch();

    return page;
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

void MainWindow::ShowWip(const QString& text)
{
    wipLabel->setText(text + " (work in progress)");
    pages->setCurrentWidget(wipPage);
}

void MainWindow::EditTemplate(const QString& path)
{
    try
    {
        builderPage->OpenTemplate(path);
    }
    catch (const std::runtime_error& error)   // the file was changed or removed in the meantime
    {
        QMessageBox::warning(this, "CampaignForge", QString::fromStdString(error.what()));
        return;
    }
    pages->setCurrentWidget(builderPage);
}

void MainWindow::PlayTemplate(const QString& path)
{
    try
    {
        playersPage->OpenTemplate(path);
    }
    catch (const std::runtime_error& error)   // the file was changed or removed in the meantime
    {
        QMessageBox::warning(this, "CampaignForge", QString::fromStdString(error.what()));
        return;
    }
    pages->setCurrentWidget(playersPage);
}
