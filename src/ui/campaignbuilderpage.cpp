#include "ui/campaignbuilderpage.h"

#include <QComboBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "persistence/cforgestorage.h"
#include "ui/builderforms.h"
#include "ui/listtab.h"
#include "ui/mapview.h"
#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/poi.h"

CampaignBuilderPage::CampaignBuilderPage(const QString& templatesFolder, QWidget* parent)
    : QWidget(parent), templatesFolder(templatesFolder)
{
    title = MakeTitle("");

    tabs = new QTabWidget;
    tabs->addTab(BuildGeneralTab(), "General");
    AddListTabs();
    tabs->addTab(BuildPlayersTab(), "Players");
    for (int i = 0; i < tabs->count(); i++)
        tabs->setTabText(i, QString::number(i + 1) + ". " + tabs->tabText(i));

    QPushButton* back = new QPushButton("Back to menu");
    previousButton = new QPushButton;
    nextButton = new QPushButton;
    saveButton = new QPushButton;
    connect(back, &QPushButton::clicked, this, &CampaignBuilderPage::Back);
    connect(saveButton, &QPushButton::clicked, this, &CampaignBuilderPage::Save);
    connect(previousButton, &QPushButton::clicked, this, [this]() { tabs->setCurrentIndex(tabs->currentIndex() - 1); });
    connect(nextButton, &QPushButton::clicked, this, [this]() { tabs->setCurrentIndex(tabs->currentIndex() + 1); });
    connect(tabs, &QTabWidget::currentChanged, this, &CampaignBuilderPage::ShowStep);
    ShowStep();

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(previousButton);
    buttons->addWidget(nextButton);
    buttons->addWidget(saveButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(tabs);
    layout->addLayout(buttons);
}

CampaignBuilderPage::~CampaignBuilderPage() = default;

// ---- Building the tabs ----

QWidget* CampaignBuilderPage::BuildGeneralTab()
{
    nameField = new QLineEdit;
    nameField->setMaxLength(100);   // the name is also used as the file name
    descriptionField = new QPlainTextEdit;
    mainQuestField = new QComboBox;
    QPushButton* newQuest = new QPushButton("New quest");

    connect(nameField, &QLineEdit::textChanged, this, [this]() { changed = true; });
    connect(descriptionField, &QPlainTextEdit::textChanged, this, [this]() { changed = true; });
    connect(mainQuestField, &QComboBox::currentIndexChanged, this, [this](int row)
    {
        campaign->SetMainQuest(row > 0 ? campaign->GetQuests()[row - 1].get() : nullptr);   // row 0 is "None"
        changed = true;
        RefreshTabs();
    });
    connect(newQuest, &QPushButton::clicked, this, [this]()
    {
        if (!AddQuestForm(this, *campaign))
            return;
        campaign->SetMainQuest(campaign->GetQuests().back().get());   // made here, so meant as the main quest
        changed = true;
        RefreshTabs();
    });

    QWidget* tab = new QWidget;
    QFormLayout* form = new QFormLayout(tab);
    form->addRow("Name", nameField);
    form->addRow("Description", descriptionField);
    QHBoxLayout* questRow = new QHBoxLayout;
    questRow->addWidget(mainQuestField, 1);
    questRow->addWidget(newQuest);
    form->addRow("Main quest", questRow);
    return tab;
}

QWidget* CampaignBuilderPage::BuildPlayersTab()
{
    minPlayersField = new QSpinBox;
    minPlayersField->setRange(1, 99);
    maxPlayersField = new QSpinBox;
    maxPlayersField->setRange(1, 99);
    statMethodField = MakeEnumBox(StatMethod::MANUAL);
    startingItems = new QListWidget;

    connect(minPlayersField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(maxPlayersField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(statMethodField, &QComboBox::currentIndexChanged, this, [this]() { changed = true; });

    // Ticking an item goes straight to the campaign, so it knows the item is in use
    connect(startingItems, &QListWidget::itemChanged, this, [this](QListWidgetItem* row)
    {
        const ItemID id = campaign->GetItems()[startingItems->row(row)]->GetID();
        if (row->checkState() == Qt::Checked)
            campaign->AddStartingItem(id);
        else
            campaign->RemoveStartingItem(id);
        changed = true;
    });

    QWidget* tab = new QWidget;
    QFormLayout* form = new QFormLayout(tab);
    form->addRow("Minimum players", minPlayersField);
    form->addRow("Maximum players", maxPlayersField);
    form->addRow("How players get their stats", statMethodField);
    form->addRow("New characters start with", startingItems);
    return tab;
}

void CampaignBuilderPage::AddListTabs()
{
    // Each tab gets its explanation and functions for its rows, Add, Remove and Details
    auto addTab = [this](const QString& name, const QString& hint, std::function<QStringList()> getRows,
                         std::function<bool()> add, std::function<void(int)> remove, std::function<void(int)> details)
    {
        ListTab* tab = new ListTab(hint, getRows, add, remove, details);
        connect(tab, &ListTab::Changed, this, [this]()
        {
            changed = true;
            RefreshTabs();   // a form can also make things that belong on another tab
        });
        listTabs.push_back(tab);
        tabs->addTab(tab, name);
        return tab;
    };

    ListTab* biomes = addTab("Biomes", "Draw the areas of your map, such as a forest or a desert: hold the mouse button and draw around the area.",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Biome>& b : campaign->GetMap().GetBiomes())
                rows.append(ToQt(b->GetName() + " (" + ToString(b->GetKind()) + ")"));
            return rows;
        },
        nullptr,   // you add them on the map
        [this](int row) { campaign->GetMap().RemoveBiome(*campaign->GetMap().GetBiomes()[row]); },
        [this](int row) { BiomeDetailsForm(this, *campaign->GetMap().GetBiomes()[row]); });

    ListTab* places = addTab("Places", "Click inside a biome to put a city, castle or dungeon there, or drag a place to move it. In the details you add NPCs, enemies and items.",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
                rows.append(ToQt(p->GetName() + " (" + ToString(p->GetKind()) + "): " + p->Describe()) + " NPCs: "
                            + QString::number(p->GetResidents().size()));
            return rows;
        },
        nullptr,
        [this](int row) { campaign->GetMap().RemovePoi(*campaign->GetMap().GetPois()[row]); },
        [this](int row) { PoiDetailsForm(this, *campaign, *campaign->GetMap().GetPois()[row]); });
    places->SetNeeds([this]() { return campaign->GetMap().GetBiomes().empty(); },
                     "A place needs a biome to lie in.", "Create a biome first",
                     [this, biomes]() { tabs->setCurrentWidget(biomes); });
    AddMaps(biomes, places);

    addTab("NPCs", "Everyone in your campaign who isn't a player or an enemy. In the details you choose their quests.",
        [this]()
        {
            QStringList rows;
            for (const Character* c : GetCharacters(*campaign, false))
                rows.append(ToQt(c->GetInfo().name + " (" + static_cast<const NPC*>(c)->GetRole() + ")"));
            return rows;
        },
        [this]() { return AddNpcForm(this, *campaign); },
        [this](int row) { campaign->RemoveCharacter(*GetCharacters(*campaign, false)[row]); },
        [this](int row) { NpcDetailsForm(this, *campaign, static_cast<NPC&>(*GetCharacters(*campaign, false)[row])); });

    addTab("Enemies", "Who the players fight. In the details you choose what they drop.",
        [this]()
        {
            QStringList rows;
            for (const Character* c : GetCharacters(*campaign, true))
            {
                const Enemy* enemy = static_cast<const Enemy*>(c);
                rows.append(ToQt(c->GetInfo().name) + " (challenge " + QString::number(enemy->GetChallangeRating())
                            + ", " + QString::number(enemy->GetDrops().GetDrops().size()) + " drops)");
            }
            return rows;
        },
        [this]() { return AddEnemyForm(this, *campaign); },
        [this](int row) { campaign->RemoveCharacter(*GetCharacters(*campaign, true)[row]); },
        [this](int row) { EnemyDetailsForm(this, *campaign, static_cast<Enemy&>(*GetCharacters(*campaign, true)[row])); });

    addTab("Quests", "The quests in your campaign. NPCs give them to the players. You choose the main quest in General.",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
                rows.append(ToQt(q->GetTitle()) + (q.get() == campaign->GetMainQuest() ? " (main quest)" : ""));
            return rows;
        },
        [this]() { return AddQuestForm(this, *campaign); },
        [this](int row) { campaign->RemoveQuest(*campaign->GetQuests()[row]); },
        [this](int row) { QuestDetailsForm(this, *campaign, *campaign->GetQuests()[row]); });

    addTab("Items", "The items in your campaign. Places and enemies can drop them, and new characters can start with them.",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Item>& i : campaign->GetItems())
                rows.append(ToQt(i->GetName() + " (" + ToString(i->GetType()) + ")"));
            return rows;
        },
        [this]() { return AddItemForm(this, *campaign); },
        [this](int row) { campaign->RemoveItem(campaign->GetItems()[row]->GetID()); },
        nullptr);
}

void CampaignBuilderPage::AddMaps(ListTab* biomes, ListTab* places)
{
    biomeMap = new MapView(MapView::Mode::DRAW_BIOMES);
    biomes->AddBeside(biomeMap);
    connect(biomes, &ListTab::Selected, biomeMap, &MapView::SetSelected);
    connect(biomeMap, &MapView::BiomeClicked, biomes, &ListTab::Select);
    connect(biomeMap, &MapView::BiomeDrawn, this, [this](const std::vector<Coordinate>& outline)
    {
        if (AddBiomeForm(this, *campaign, outline))
            MapChanged();
    });

    placeMap = new MapView(MapView::Mode::PLACE_POIS);
    places->AddBeside(placeMap);
    connect(places, &ListTab::Selected, placeMap, &MapView::SetSelected);
    connect(placeMap, &MapView::PlaceClicked, places, &ListTab::Select);
    connect(placeMap, &MapView::SpotClicked, this, [this](Coordinate position)
    {
        if (AddPoiForm(this, *campaign, position))
            MapChanged();
    });
    connect(placeMap, &MapView::PlaceMoved, this, [this](int row, Coordinate position)
    {
        const Biome* biome = campaign->GetMap().GetBiomeAt(position);
        if (biome == nullptr)
        {
            ShowError(this, "A place has to lie inside a biome.");
            return;
        }
        campaign->GetMap().GetPois()[row]->MoveTo(position, biome);
        MapChanged();
    });
}

void CampaignBuilderPage::MapChanged()
{
    changed = true;
    RefreshTabs();
}

void CampaignBuilderPage::ShowStep()
{
    const int step = tabs->currentIndex();
    previousButton->setVisible(step > 0);
    nextButton->setVisible(step < tabs->count() - 1);
    previousButton->setText("Previous");
    nextButton->setText("Next: " + tabs->tabText(step + 1));
}

void CampaignBuilderPage::RefreshTabs()
{
    for (ListTab* tab : listTabs)
        tab->Refresh();
    biomeMap->update();
    placeMap->update();
    ShowMainQuest();
    ShowStartingItems();
}

// ---- Opening and saving ----

void CampaignBuilderPage::StartNew(bool custom)
{
    campaign = std::make_unique<Campaign>();
    campaign->SetCustom(custom);
    path.clear();
    title->setText("Create campaign");
    saveButton->setText("Create campaign");
    ShowCampaign();
}

void CampaignBuilderPage::OpenTemplate(const QString& templatePath)
{
    campaign = CForgeStorage().Load(ToPath(templatePath));
    path = templatePath;
    title->setText("Edit campaign");
    saveButton->setText("Save changes");
    ShowCampaign();
}

void CampaignBuilderPage::ShowCampaign()
{
    nameField->setText(ToQt(campaign->GetName()));
    descriptionField->setPlainText(ToQt(campaign->GetDescription()));
    minPlayersField->setValue(campaign->GetMinPlayers());
    maxPlayersField->setValue(campaign->GetMaxPlayers());
    statMethodField->setCurrentIndex(static_cast<int>(campaign->GetStatMethod()));
    biomeMap->SetMap(&campaign->GetMap());
    placeMap->SetMap(&campaign->GetMap());
    RefreshTabs();

    tabs->setCurrentIndex(0);
    changed = false;   // filling in the fields is not a change by the user
}

void CampaignBuilderPage::ShowMainQuest()
{
    mainQuestField->blockSignals(true);   // filling the list isn't the same as choosing
    mainQuestField->clear();
    mainQuestField->addItem("None");
    for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
    {
        mainQuestField->addItem(ToQt(q->GetTitle()));
        if (q.get() == campaign->GetMainQuest())
            mainQuestField->setCurrentIndex(mainQuestField->count() - 1);
    }
    mainQuestField->blockSignals(false);
}

void CampaignBuilderPage::ShowStartingItems()
{
    const std::vector<ItemID>& chosen = campaign->GetStartingItems();

    startingItems->blockSignals(true);   // filling the list isn't the same as ticking
    startingItems->clear();
    for (const std::unique_ptr<Item>& i : campaign->GetItems())
    {
        const bool isChosen = std::find(chosen.begin(), chosen.end(), i->GetID()) != chosen.end();
        QListWidgetItem* row = new QListWidgetItem(ToQt(i->GetName()), startingItems);
        row->setCheckState(isChosen ? Qt::Checked : Qt::Unchecked);
    }
    startingItems->blockSignals(false);
}

void CampaignBuilderPage::Save()
{
    const QString name = nameField->text().trimmed();
    if (name.isEmpty())
    {
        ShowError(this, "Give the campaign a name first.");
        return;
    }

    // A new campaign gets a file named after it. An edited one keeps the file it came from.
    QString file = path;
    if (file.isEmpty())
    {
        file = templatesFolder + "/" + FileNameFor(name) + ".cforge";
        if (QFile::exists(file))
        {
            ShowError(this, "There is already a campaign with this name.");
            return;
        }
    }

    try
    {
        campaign->SetName(name.toStdString());
        campaign->SetDescription(descriptionField->toPlainText().toStdString());
        campaign->SetPlayerLimits(minPlayersField->value(), maxPlayersField->value());
        campaign->SetStatMethod(PickedEnum<StatMethod>(statMethodField));
    }
    catch (const std::logic_error& error)   // the campaign refused a value
    {
        ShowError(this, ToQt(error.what()));
        return;
    }

    if (!CForgeStorage().Save(*campaign, ToPath(file)))
    {
        ShowError(this, "The campaign could not be saved to " + file);
        return;
    }

    path = file;
    changed = false;
    emit Saved();
}

void CampaignBuilderPage::Back()
{
    if (changed && !Confirm(this, "Go back without saving? Your changes are lost."))
        return;
    emit BackClicked();
}
