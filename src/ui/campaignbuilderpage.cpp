#include "ui/campaignbuilderpage.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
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
#include "ui/icons.h"
#include "ui/listtab.h"
#include "ui/mapshapes.h"
#include "ui/mapview.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/poi.h"

namespace cforge
{

CampaignBuilderPage::CampaignBuilderPage(const QString& templatesFolder, QWidget* parent)
    : QWidget(parent), templatesFolder(templatesFolder)
{
    title = MakeTitle("");

    tabs = new QTabWidget;
    tabs->addTab(BuildGeneralTab(), "The story");
    AddListTabs();
    tabs->addTab(BuildPlayersTab(), "Heroes");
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
    ShowStep();
}

CampaignBuilderPage::~CampaignBuilderPage() = default;

// ---- Building the tabs ----

QWidget* CampaignBuilderPage::BuildGeneralTab()
{
    nameField = new QLineEdit;
    nameField->setMaxLength(100);   // the name is also used as the file name
    nameField->setFont(TitleFont(15));   // like on the cover
    descriptionField = new QPlainTextEdit;
    descriptionField->setMaximumHeight(90);
    prologueField = new QPlainTextEdit;
    prologueField->setPlaceholderText("The story that the players read before the campaign starts");
    videoField = new QLineEdit;
    videoField->setPlaceholderText("Paste a link, or upload a video");
    QPushButton* uploadVideo = new QPushButton("Upload video");
    mainQuestField = new QComboBox;
    QPushButton* newQuest = new QPushButton("New quest");

    connect(nameField, &QLineEdit::textChanged, this, [this]() { changed = true; });
    connect(descriptionField, &QPlainTextEdit::textChanged, this, [this]() { changed = true; });
    connect(prologueField, &QPlainTextEdit::textChanged, this, [this]() { changed = true; });
    connect(videoField, &QLineEdit::textChanged, this, [this]() { changed = true; });
    connect(uploadVideo, &QPushButton::clicked, this, &CampaignBuilderPage::ChooseVideo);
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
    form->addRow("Prologue", prologueField);
    QHBoxLayout* videoRow = new QHBoxLayout;
    videoRow->addWidget(videoField, 1);
    videoRow->addWidget(uploadVideo);
    form->addRow("Prologue video", videoRow);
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
    goldField = new QSpinBox;
    goldField->setRange(0, 100000);
    statMethodField = MakeEnumBox(StatMethod::MANUAL);
    statPointsField = new QSpinBox;
    statPointsField->setRange(0, 54);   // 54 makes every stat 15, the most you can buy
    levelPointsField = new QSpinBox;
    levelPointsField->setRange(0, 10);
    rulesButton = new QPushButton("Change the rules...");
    connect(rulesButton, &QPushButton::clicked, this, [this]()
    {
        if (RulesForm(this, *campaign))
            changed = true;
    });
    abilitiesButton = new QPushButton("Own class abilities...");
    connect(abilitiesButton, &QPushButton::clicked, this, [this]()
    {
        if (AbilitiesForm(this, *campaign))
            changed = true;
    });
    startingItems = new QListWidget;

    connect(minPlayersField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(maxPlayersField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(goldField, &QSpinBox::valueChanged, this, [this](int gold)
    {
        campaign->AddGold(gold - campaign->GetGold());
        changed = true;
    });
    connect(statMethodField, &QComboBox::currentIndexChanged, this, [this]()
    {
        changed = true;
        statPointsField->setEnabled(PickedEnum<StatMethod>(statMethodField) == StatMethod::POINT_BUY);
    });
    connect(statPointsField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(levelPointsField, &QSpinBox::valueChanged, this, [this]() { changed = true; });

    // Ticking an item goes straight to the campaign, so it knows the item is in use
    connect(startingItems, &QListWidget::itemChanged, this, [this](QListWidgetItem* row)
    {
        const ItemID id = row->data(Qt::UserRole).toInt();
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
    form->addRow("Gold of the group", goldField);
    form->addRow("How players get their stats", statMethodField);
    form->addRow("Points to divide at the start", statPointsField);
    form->addRow("Stat points per new level", levelPointsField);
    form->addRow("Rules of the game", rulesButton);
    form->addRow("Abilities of the classes", abilitiesButton);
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

    ListTab* biomes = addTab("Lands", "Draw the areas of your map, such as a forest or a desert: hold the mouse button and draw around the area. A line from edge to edge fills the smallest side. With the fill tool, a click fills the empty space around it. On your own map the players don't see the colors.",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Biome>& b : campaign->GetMap().GetBiomes())
                rows.append(ToQt(b->GetName() + " (" + b->KindName() + ")"));
            return rows;
        },
        nullptr,   // you add them on the map
        [this](int row) { campaign->GetMap().RemoveBiome(*campaign->GetMap().GetBiomes()[row]); },
        [this](int row) { BiomeDetailsForm(this, *campaign, *campaign->GetMap().GetBiomes()[row]); });

    ListTab* places = addTab("Places", "Click inside a biome to put a city, castle, dungeon or enemies there, or drag them to move them. Every place has its own map: double-click it, or select it and click Go inside, to put buildings, rooms and enemies in it. In the details you add NPCs, enemies and items, and you can hide the place until the players discover it. The banner is where the players start, Set start moves it, also into the wild.",
        [this]()
        {
            QStringList rows;
            for (const POI* p : GetSortedPlaces(*campaign))
            {
                QString arrows;   // one for every place around it
                for (const POI* outer = p->GetParent(); outer != nullptr; outer = outer->GetParent())
                    arrows += "- ";
                rows.append(arrows + ToQt(p->Summary()) + " NPCs: "
                            + QString::number(p->GetResidents().size()) + (p->IsHidden() ? " (hidden)" : ""));
            }
            return rows;
        },
        nullptr,
        [this](int row) { campaign->RemovePlace(*GetSortedPlaces(*campaign)[row]); },
        [this](int row) { PoiDetailsForm(this, *campaign, *GetSortedPlaces(*campaign)[row]); });
    places->SetIcons([this](int row) { return IconFor(*GetSortedPlaces(*campaign)[row]); });
    places->SetNeeds([this]() { return campaign->GetMap().GetBiomes().empty(); },
                     "A place needs a biome to lie in.", "Create a biome first",
                     [this, biomes]() { tabs->setCurrentWidget(biomes); });
    AddMaps(biomes, places);

    ListTab* roads = addTab("Roads", "Choose a kind of road, hold the mouse button and draw it from place to place. A main road is fast and always safe, but the players pay toll. A dirt path is free, but slower and less safe. Without a road they go through the wilderness: slow and dangerous, but the only way to find hidden places.",
        [this]()
        {
            QStringList rows;
            for (const Road& r : campaign->GetMap().GetRoads())
                rows.append(ToQt(ToString(r.way)) + ": " + NearestPlace(r.points.front()) + " to " + NearestPlace(r.points.back()));
            return rows;
        },
        nullptr,   // you draw them on the map
        [this](int row) { campaign->GetMap().RemoveRoad(row); },
        nullptr);
    AddRoadsTab(roads);

    ListTab* npcs = addTab("People", "Everyone in your campaign who isn't a player or an enemy. In the details you choose their quests.",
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
    npcs->SetIcons([this](int row) { return QIcon(PortraitFor(*GetCharacters(*campaign, false)[row], 48)); });
    npcs->SetCards([this](int row) { return CharacterCard(*GetCharacters(*campaign, false)[row], *campaign); });

    ListTab* enemies = addTab("Monsters", "Who the players fight. In the details you choose what they drop.",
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
    enemies->SetIcons([this](int row) { return IconFor(*GetCharacters(*campaign, true)[row]); });
    enemies->SetCards([this](int row) { return CharacterCard(*GetCharacters(*campaign, true)[row], *campaign); });

    addTab("Groups", "Groups of enemies, such as 10 goblins and their leader. You put a group in a place, just like one enemy.",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<EnemyGroup>& g : campaign->GetGroups())
            {
                QStringList members;
                for (const GroupMember& m : g->GetMembers())
                    members.append(QString::number(m.amount) + " x " + ToQt(m.enemy->GetInfo().name));
                rows.append(ToQt(g->GetName()) + ": " + members.join(", "));
            }
            return rows;
        },
        [this]() { return AddGroupForm(this, *campaign); },
        [this](int row) { campaign->RemoveGroup(*campaign->GetGroups()[row]); },
        [this](int row) { GroupDetailsForm(this, *campaign, *campaign->GetGroups()[row]); });

    ListTab* quests = addTab("Quests", "The quests in your campaign. NPCs give them to the players. You choose the main quest in The story.",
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

    quests->SetCards([this](int row) { return QuestCard(*campaign->GetQuests()[row], *campaign); });

    ListTab* items = addTab("Treasure", "The items in your campaign. Places and enemies can drop them, and new characters can start with them.",
        [this]()
        {
            QStringList rows;
            for (const Item* i : GetSortedItems(*campaign))
                rows.append(ToQt(ToString(i->GetType()) + ": " + i->GetName()));
            return rows;
        },
        [this]() { return AddItemForm(this, *campaign); },
        [this](int row) { campaign->RemoveItem(GetSortedItems(*campaign)[row]->GetID()); },
        [this](int row) { ItemDetailsForm(this, *campaign, *GetSortedItems(*campaign)[row]); });
    items->SetIcons([this](int row) { return IconFor(*GetSortedItems(*campaign)[row]); });
    items->SetCards([this](int row) { return ItemCard(*GetSortedItems(*campaign)[row]); });

    addTab("Crafting", "What the players can make. A recipe says which item they get and which materials it needs. They find or buy the materials, and craft wherever there are no enemies.",
        [this]()
        {
            QStringList rows;
            for (const Recipe& r : campaign->GetRecipes())
            {
                QStringList needs;
                for (const Ingredient& i : r.ingredients)
                    needs.append(QString::number(i.amount) + " x " + ToQt(campaign->GetItem(i.item)->GetName()));
                rows.append(ToQt(campaign->GetItem(r.result)->GetName()) + ": " + needs.join(", "));
            }
            return rows;
        },
        [this]() { return AddRecipeForm(this, *campaign); },
        [this](int row)
        {
            std::vector<Recipe> recipes = campaign->GetRecipes();
            recipes.erase(recipes.begin() + row);
            campaign->SetRecipes(recipes);
        },
        [this](int row) { RecipeDetailsForm(this, *campaign, row); });

    addTab("On the road", "Your own events that can happen while the players travel off the main road: somebody rolls a skill check, and it goes well or badly. They come on top of the built-in events.",
        [this]()
        {
            QStringList rows;
            for (const TravelEvent& e : campaign->GetTravelEvents())
                rows.append(ToQt(e.title + " (" + (e.land ? ToString(*e.land) : std::string("Everywhere")) + ", " + ToString(e.skill) + ")"));
            return rows;
        },
        [this]() { return AddTravelEventForm(this, *campaign); },
        [this](int row)
        {
            std::vector<TravelEvent> events = campaign->GetTravelEvents();
            events.erase(events.begin() + row);
            campaign->SetTravelEvents(events);
        },
        [this](int row) { TravelEventDetailsForm(this, *campaign, row); });
}

void CampaignBuilderPage::AddMaps(ListTab* biomes, ListTab* places)
{
    biomeMap = new MapView(MapView::Mode::DRAW_BIOMES);
    biomes->AddBeside(biomeMap);
    connect(biomes, &ListTab::Selected, biomeMap, &MapView::SetSelected);
    connect(biomeMap, &MapView::BiomeClicked, biomes, &ListTab::Select);
    connect(biomeMap, &MapView::BiomeDrawn, this, [this](const std::vector<Coordinate>& outline)
    {
        if (AddBiomeForm(this, *campaign, outline, false))
            MapChanged();
    });
    connect(biomeMap, &MapView::SpaceFilled, this, [this](Coordinate position)
    {
        const std::vector<Coordinate> outline = FindEmptySpace(campaign->GetMap(), position);
        if (!outline.empty() && AddBiomeForm(this, *campaign, outline, true))
            MapChanged();
    });

    QPushButton* fill = new QPushButton("Fill tool");
    fill->setCheckable(true);
    connect(fill, &QPushButton::toggled, biomeMap, &MapView::SetFilling);
    biomes->AddButton(fill);
    QPushButton* random = new QPushButton("Random biomes");
    connect(random, &QPushButton::clicked, this, [this]()
    {
        if (GenerateBiomesForm(this, *campaign))
            MapChanged();
    });
    biomes->AddButton(random);

    QPushButton* uploadWorldMap = new QPushButton("Upload map");
    standardWorldMap = new QPushButton("Standard map");
    connect(uploadWorldMap, &QPushButton::clicked, this, [this]()
    {
        const QString image = UploadPicture(this);
        if (!image.isEmpty())
            SetMapImage(image.toStdString(), nullptr);
    });
    connect(standardWorldMap, &QPushButton::clicked, this, [this]() { SetMapImage("", nullptr); });
    biomes->AddButton(uploadWorldMap);
    biomes->AddButton(standardWorldMap);

    placeMap = new MapView(MapView::Mode::PLACE_POIS);
    places->AddBeside(placeMap);
    connect(places, &ListTab::Selected, this, &CampaignBuilderPage::SelectedPlaceChanged);
    connect(placeMap, &MapView::PlaceClicked, this, [this, places](int row)
    {
        if (startButton->isChecked())
            SetStart(campaign->GetMap().GetPois()[row]->GetCoordinates());
        else
            places->Select(PlaceRow(row));
    });
    connect(placeMap, &MapView::PlaceDoubleClicked, this, [this]() { insideButton->click(); });

    startButton = new QPushButton("Set start");
    startButton->setCheckable(true);
    startButton->setToolTip("Click this, and then a place or any other spot on the map. The banner shows where the players start.");
    places->AddButton(startButton);

    insideButton = new QPushButton("Go inside");
    outsideButton = new QPushButton("Go back");
    connect(insideButton, &QPushButton::clicked, this, [this, places]()
    {
        if (places->GetSelected() < 0)
        {
            ShowError(this, "Select a place first.");
            return;
        }
        POI* place = GetSortedPlaces(*campaign)[places->GetSelected()];
        if (place->GetKind() != POIKind::ENEMIES)   // they have no inside
            ShowPlaceMap(place);
    });
    connect(outsideButton, &QPushButton::clicked, this, [this, places]()
    {
        const POI* left = openPlace;
        ShowPlaceMap(nullptr);
        const std::vector<POI*> sorted = GetSortedPlaces(*campaign);
        const int row = static_cast<int>(std::find(sorted.begin(), sorted.end(), left) - sorted.begin());
        places->Select(row);
        SelectedPlaceChanged(row);   // it can already be selected, then the list doesn't tell it again
    });
    places->AddButton(insideButton);
    places->AddButton(outsideButton);

    QPushButton* uploadPlaceMap = new QPushButton("Upload map");
    standardPlaceMap = new QPushButton("Standard map");
    connect(uploadPlaceMap, &QPushButton::clicked, this, [this]()
    {
        const QString image = UploadPicture(this);
        if (!image.isEmpty())
            SetMapImage(image.toStdString(), openPlace);
    });
    connect(standardPlaceMap, &QPushButton::clicked, this, [this]() { SetMapImage("", openPlace); });
    places->AddButton(uploadPlaceMap);
    places->AddButton(standardPlaceMap);

    connect(placeMap, &MapView::SpotClicked, this, [this, places](Coordinate position)
    {
        if (startButton->isChecked())
        {
            SetStart(position);   // in the wild
            return;
        }
        if (!AddPoiForm(this, *campaign, position, openPlace))
            return;
        MapChanged();
        places->Select(PlaceRow(static_cast<int>(campaign->GetMap().GetPois().size()) - 1));   // the new one is last
    });
    connect(placeMap, &MapView::PlaceMoved, this, [this](int row, Coordinate position)
    {
        const Biome* biome = campaign->GetMap().GetBiomeAt(position);
        if (openPlace == nullptr && biome == nullptr)
        {
            ShowError(this, "A place has to lie inside a biome.");
            return;
        }
        POI& place = *campaign->GetMap().GetPois()[row];
        const bool isStart = campaign->HasPartyPosition() && campaign->GetPartyPlace() == &place;
        place.MoveTo(position, openPlace == nullptr ? biome : nullptr);
        if (isStart)
            campaign->SetPartyPosition(position);   // the players still start in this place
        MapChanged();
    });
}

void CampaignBuilderPage::AddRoadsTab(ListTab* roads)
{
    roadMap = new MapView(MapView::Mode::DRAW_ROADS);
    roads->AddBeside(roadMap);
    connect(roads, &ListTab::Selected, roadMap, &MapView::SetSelected);

    QPushButton* mainRoad = new QPushButton("Main road");
    QPushButton* dirtPath = new QPushButton("Dirt path");
    QButtonGroup* kinds = new QButtonGroup(roads);   // one of them is always on
    for (QPushButton* button : {mainRoad, dirtPath})
    {
        button->setCheckable(true);
        kinds->addButton(button);
        roads->AddButton(button);
    }
    mainRoad->setChecked(true);
    connect(roadMap, &MapView::RoadDrawn, this, [this, mainRoad](const std::vector<Coordinate>& points)
    {
        AddRoad(points, mainRoad->isChecked() ? Way::MAIN_ROAD : Way::DIRT_PATH);
        MapChanged();
    });
}

void CampaignBuilderPage::AddRoad(std::vector<Coordinate> points, Way way)
{
    // A road that ends close to a place or to another road is connected to it
    for (Coordinate* end : {&points.front(), &points.back()})
    {
        double nearest = 30;
        const Coordinate drawn = *end;
        auto connectTo = [&](Coordinate c)
        {
            if (Distance(c, drawn) < nearest)
            {
                nearest = Distance(c, drawn);
                *end = c;
            }
        };
        for (const Road& road : campaign->GetMap().GetRoads())
        {
            for (const Coordinate c : road.points)
                connectTo(c);
        }
        nearest = std::max(nearest, 25.0);   // a place is more important than a road
        for (const POI* p : campaign->GetMap().GetPlacesInside(nullptr))
            connectTo(p->GetCoordinates());
    }
    campaign->GetMap().AddRoad({way, points});
}

QString CampaignBuilderPage::NearestPlace(Coordinate position) const
{
    for (const POI* p : campaign->GetMap().GetPlacesInside(nullptr))
    {
        if (Distance(p->GetCoordinates(), position) < 5)
            return ToQt(p->GetName());
    }
    return "the wild";
}

void CampaignBuilderPage::SetStart(Coordinate position)
{
    campaign->SetPartyPosition(position);
    startButton->setChecked(false);
    MapChanged();
}

void CampaignBuilderPage::SelectedPlaceChanged(int row)
{
    POI* place = row < 0 ? nullptr : GetSortedPlaces(*campaign)[row];
    if (place != nullptr && place != openPlace && place->GetParent() != openPlace)
    {
        // It lies on another map, so show that one
        for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
        {
            if (p.get() == place->GetParent())
                ShowPlaceMap(p.get());
        }
        if (place->GetParent() == nullptr)
            ShowPlaceMap(nullptr);
    }

    placeMap->SetSelected(-1);
    const std::vector<std::unique_ptr<POI>>& all = campaign->GetMap().GetPois();
    for (int i = 0; i < static_cast<int>(all.size()); i++)
    {
        if (all[i].get() == place)
            placeMap->SetSelected(i);
    }
}

void CampaignBuilderPage::ShowPlaceMap(POI* place)
{
    openPlace = place;
    placeMap->OpenPlace(place);
    ShowMapButtons();
}

void CampaignBuilderPage::SetMapImage(const std::string& image, POI* place)
{
    if (place != nullptr)
        place->SetMapImage(image);
    else
        campaign->GetMap().SetMapImage(image);
    MapChanged();
}

void CampaignBuilderPage::ShowMapButtons()
{
    outsideButton->setVisible(openPlace != nullptr);
    startButton->setVisible(openPlace == nullptr);   // the players start on the map of the world
    if (openPlace != nullptr)
        startButton->setChecked(false);
    standardWorldMap->setVisible(!campaign->GetMap().GetMapImage().empty());
    standardPlaceMap->setVisible(
        !(openPlace != nullptr ? openPlace->GetMapImage() : campaign->GetMap().GetMapImage()).empty());
}

int CampaignBuilderPage::PlaceRow(int mapRow) const
{
    const std::vector<POI*> sorted = GetSortedPlaces(*campaign);
    const POI* place = campaign->GetMap().GetPois()[mapRow].get();
    return static_cast<int>(std::find(sorted.begin(), sorted.end(), place) - sorted.begin());
}

void CampaignBuilderPage::ChooseVideo()
{
    const QString file = QFileDialog::getOpenFileName(this, "Choose a video", "", "Videos (*.mp4 *.mov *.avi *.mkv *.webm *.wmv)");
    if (file.isEmpty())
        return;

    const QString copy = CopyToUploads(file);
    if (copy.isEmpty())
        ShowError(this, "The video could not be copied to assets/uploads.");
    else
        videoField->setText(copy);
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
    // The place that was open can be removed
    const std::vector<POI*> places = GetSortedPlaces(*campaign);
    if (std::find(places.begin(), places.end(), openPlace) == places.end())
        ShowPlaceMap(nullptr);

    for (ListTab* tab : listTabs)
        tab->Refresh();
    biomeMap->update();
    roadMap->update();
    if (campaign->HasPartyPosition() || !campaign->GetMap().GetPois().empty())
        placeMap->SetParty(campaign->GetPartyPosition());
    else
        placeMap->SetParty(std::nullopt);
    ShowMapButtons();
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
    prologueField->setPlainText(ToQt(campaign->GetPrologue()));
    videoField->setText(ToQt(campaign->GetPrologueVideo()));
    minPlayersField->setValue(campaign->GetMinPlayers());
    goldField->setValue(campaign->GetGold());
    maxPlayersField->setValue(campaign->GetMaxPlayers());
    statMethodField->setCurrentIndex(static_cast<int>(campaign->GetStatMethod()));
    statPointsField->setValue(campaign->GetStatPoints());
    levelPointsField->setValue(campaign->GetPointsPerLevel());
    statPointsField->setEnabled(campaign->GetStatMethod() == StatMethod::POINT_BUY);
    // A standard campaign uses the rules as they are
    QFormLayout* rulesForm = static_cast<QFormLayout*>(rulesButton->parentWidget()->layout());
    for (QWidget* field : std::initializer_list<QWidget*>{statPointsField, levelPointsField, rulesButton, abilitiesButton})
        rulesForm->setRowVisible(field, campaign->IsCustom());
    biomeMap->SetMap(&campaign->GetMap());
    placeMap->SetMap(&campaign->GetMap());
    roadMap->SetMap(&campaign->GetMap());
    ShowPlaceMap(nullptr);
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
    for (const Item* i : GetSortedItems(*campaign))
    {
        const bool isChosen = std::find(chosen.begin(), chosen.end(), i->GetID()) != chosen.end();
        QListWidgetItem* row = new QListWidgetItem(IconFor(*i), ToQt(i->GetName()), startingItems);
        row->setData(Qt::UserRole, i->GetID());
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

    const QString video = videoField->text().trimmed();
    if (!video.isEmpty() && !video.startsWith("uploads/") && !video.startsWith("https://") && !video.startsWith("http://"))
    {
        ShowError(this, "The prologue video has to be a link that starts with https://, or an uploaded video.");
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
        campaign->SetPrologue(prologueField->toPlainText().toStdString());
        campaign->SetPrologueVideo(video.toStdString());
        campaign->SetPlayerLimits(minPlayersField->value(), maxPlayersField->value());
        campaign->SetStatMethod(PickedEnum<StatMethod>(statMethodField));
        campaign->SetStatPoints(statPointsField->value());
        campaign->SetPointsPerLevel(levelPointsField->value());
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

} // namespace cforge
