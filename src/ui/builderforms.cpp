#include "mechanics/ruleset/customruleset.h"
#include "ui/builderforms.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "content/ambience.h"
#include "content/defaultoptions.h"
#include "content/shops.h"
#include "effect/damageeffect.h"
#include "effect/healeffect.h"
#include "effect/statmodifiereffect.h"
#include "inventory/armor.h"
#include "inventory/consumable.h"
#include "inventory/equipment.h"
#include "inventory/material.h"
#include "inventory/weapon.h"
#include "ui/icons.h"
#include "ui/mapshapes.h"
#include "ui/panel.h"
#include "ui/uihelpers.h"
#include "world/castle.h"
#include "world/caves.h"
#include "world/city.h"
#include "world/coast.h"
#include "world/desert.h"
#include "world/dungeon.h"
#include "world/forest.h"
#include "world/enemyspot.h"
#include "world/interior.h"
#include "world/jungle.h"
#include "world/mountain.h"
#include "world/plains.h"
#include "world/shop.h"
#include "world/snow.h"
#include "world/swamp.h"
#include "world/volcanic.h"

namespace cforge
{

// ---- Parts that every form uses ----

std::vector<Character*> GetCharacters(const Campaign& campaign, bool enemies)
{
    std::vector<Character*> result;
    for (const std::unique_ptr<Character>& c : campaign.GetCharacters())
    {
        if (!c->EarnsXp() && c->IsEnemy() == enemies)   // player characters earn xp
            result.push_back(c.get());
    }
    return result;
}

std::vector<Item*> GetSortedItems(const Campaign& campaign)
{
    std::vector<Item*> result;
    for (const std::unique_ptr<Item>& i : campaign.GetItems())
        result.push_back(i.get());
    std::sort(result.begin(), result.end(), [](const Item* a, const Item* b)
    {
        return a->GetType() != b->GetType() ? a->GetType() < b->GetType() : a->GetName() < b->GetName();
    });
    return result;
}

// Adds the places inside 'outer', each followed by the places inside it
static void AddPlacesInside(const Map& map, const POI* outer, std::vector<POI*>& result)
{
    for (POI* place : map.GetPlacesInside(outer))
    {
        result.push_back(place);
        AddPlacesInside(map, place, result);
    }
}

std::vector<POI*> GetSortedPlaces(const Campaign& campaign)
{
    std::vector<POI*> result;
    AddPlacesInside(campaign.GetMap(), nullptr, result);
    return result;
}

// Shows a form with OK and Cancel. OK calls 'add'; if that throws, the message is shown and the
// form stays open so the mistake can be fixed.
static bool RunForm(QWidget* parent, const QString& title, QFormLayout* fields, std::function<void()> add,
                    const QString& okText = "OK")
{
    Panel dialog(title, parent);
    dialog.setMinimumWidth(420);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(okText);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    fields->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(fields->parentWidget());   // every form has its own widget, so no field is ever shown as a loose window
    layout->addWidget(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]()
    {
        try
        {
            add();
            dialog.accept();
        }
        catch (const std::logic_error& error)
        {
            ShowError(&dialog, ToQt(error.what()));
        }
    });

    return dialog.exec() == QDialog::Accepted;
}

static std::string ReadName(const QLineEdit* field)
{
    const QString name = field->text().trimmed();
    if (name.isEmpty())
        throw std::invalid_argument("Fill in a name first");
    return name.toStdString();
}

static QSpinBox* MakeNumberField(int min, int max, int value)
{
    QSpinBox* box = new QSpinBox;
    box->setRange(min, max);
    box->setValue(value);
    return box;
}

static QComboBox* MakeDieBox(DiceTypes chosen)
{
    QComboBox* box = new QComboBox;
    for (DiceTypes d : {DiceTypes::D4, DiceTypes::D6, DiceTypes::D8, DiceTypes::D10, DiceTypes::D12, DiceTypes::D20, DiceTypes::D100})
    {
        box->addItem("d" + QString::number(static_cast<int>(d)), static_cast<int>(d));
        if (d == chosen)
            box->setCurrentIndex(box->count() - 1);
    }
    return box;
}

template <typename E>
static QComboBox* MakeChosenBox(E last, E chosen)
{
    QComboBox* box = MakeEnumBox(last);
    box->setCurrentIndex(static_cast<int>(chosen));
    return box;
}

// A form with many fields scrolls
static QFormLayout* Scrolling(QFormLayout* fields)
{
    fields->setRowWrapPolicy(QFormLayout::WrapAllRows);   // label above its field, so it stays narrow
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidget(fields->parentWidget());
    scroll->setWidgetResizable(true);
    scroll->setMinimumSize(440, 440);
    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow(scroll);
    return form;
}

// A list where every row can be ticked, with a button to make a new one without leaving the form
class TickList : public QWidget
{
public:
    // 'getRows' gives the names, 'create' opens the form for a new one (true if it was made)
    TickList(const QString& buttonText, std::function<QStringList()> getRows, std::function<bool()> create)
    {
        list = new QListWidget;
        list->setMaximumHeight(110);
        for (const QString& name : getRows())
            AddRow(name, false);

        QPushButton* button = new QPushButton(buttonText);
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, getRows, create]()
        {
            if (!create())
                return;
            // The new one is last in the campaign. It was made for this form, so tick it.
            const QStringList names = getRows();
            for (int i = list->count(); i < names.size(); i++)
                AddRow(names[i], true);
        });

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(list);
        layout->addWidget(button);
    }

    bool IsTicked(int row) const
    {
        return list->item(row)->checkState() == Qt::Checked;
    }

    void Tick(int row)
    {
        list->item(row)->setCheckState(Qt::Checked);
    }

private:
    void AddRow(const QString& name, bool ticked)
    {
        QListWidgetItem* item = new QListWidgetItem(name, list);
        item->setCheckState(ticked ? Qt::Checked : Qt::Unchecked);
    }

    QListWidget* list = nullptr;
};

static QStringList CharacterNames(const Campaign& campaign, bool enemies)
{
    QStringList names;
    for (const Character* c : GetCharacters(campaign, enemies))
        names.append(ToQt(c->GetInfo().name));
    return names;
}

// The drops in a form: every campaign item with a tick box and a chance in percent
class DropsField : public QWidget
{
public:
    DropsField(Campaign& campaign, const DropTable& current)
    {
        QWidget* content = new QWidget;
        QVBoxLayout* contentLayout = new QVBoxLayout(content);
        lines = new QVBoxLayout;
        contentLayout->addLayout(lines);
        contentLayout->addStretch();
        for (const Item* item : GetSortedItems(campaign))
            AddRow(*item);
        for (const ItemDrop& drop : current.GetDrops())
        {
            for (const Row& row : rows)
            {
                if (row.id == drop.item)
                {
                    row.drops->setChecked(true);
                    row.chance->setValue(drop.chance);
                }
            }
        }

        QScrollArea* scroll = new QScrollArea;   // so a long list of items still fits on the screen
        scroll->setWidget(content);
        scroll->setWidgetResizable(true);
        scroll->setMaximumHeight(140);

        QPushButton* button = new QPushButton("New item");
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, &campaign]()
        {
            if (!AddItemForm(this, campaign))
                return;
            AddRow(*campaign.GetItems().back());
            rows.back().drops->setChecked(true);
        });

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(scroll);
        layout->addWidget(button);
    }

    DropTable GetDrops() const
    {
        DropTable table;
        for (const Row& row : rows)
        {
            if (row.drops->isChecked())
                table.Add(row.id, row.chance->value());
        }
        return table;
    }

private:
    struct Row
    {
        ItemID id;
        QCheckBox* drops;
        QSpinBox* chance;
    };

    void AddRow(const Item& item)
    {
        Row row;
        row.id = item.GetID();
        row.drops = new QCheckBox(ToQt(item.GetName()));
        row.drops->setIcon(IconFor(item));
        row.drops->setIconSize({24, 24});
        row.chance = MakeNumberField(1, 100, 50);
        row.chance->setSuffix(" %");
        row.chance->setEnabled(false);   // only useful when the item is ticked
        connect(row.drops, &QCheckBox::toggled, row.chance, &QWidget::setEnabled);

        QHBoxLayout* line = new QHBoxLayout;
        line->addWidget(row.drops, 1);
        line->addWidget(row.chance);
        lines->addLayout(line);
        rows.push_back(row);
    }

    QVBoxLayout* lines = nullptr;
    std::vector<Row> rows;
};

// Tick items of the campaign and give each a number: the price in a shop, or the amount in a recipe
class ItemNumberField : public QWidget
{
public:
    ItemNumberField(Campaign& campaign, const std::vector<std::pair<ItemID, int>>& current, int minimum, int maximum,
                    const QString& suffix, std::function<int(const Item&)> proposed)
        : minimum(minimum), maximum(maximum), suffix(suffix), proposed(proposed)
    {
        QWidget* content = new QWidget;
        QVBoxLayout* contentLayout = new QVBoxLayout(content);
        lines = new QVBoxLayout;
        contentLayout->addLayout(lines);
        contentLayout->addStretch();
        for (const Item* item : GetSortedItems(campaign))
            AddRow(*item);
        for (const auto& [id, amount] : current)
        {
            for (const Row& row : rows)
            {
                if (row.id == id)
                {
                    row.ticked->setChecked(true);
                    row.number->setValue(amount);
                }
            }
        }

        QScrollArea* scroll = new QScrollArea;
        scroll->setWidget(content);
        scroll->setWidgetResizable(true);
        scroll->setMaximumHeight(140);

        QPushButton* button = new QPushButton("New item");
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, &campaign]()
        {
            if (!AddItemForm(this, campaign))
                return;
            AddRow(*campaign.GetItems().back());
            rows.back().ticked->setChecked(true);
        });

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(scroll);
        layout->addWidget(button);
    }

    // The ticked items with their numbers
    std::vector<std::pair<ItemID, int>> Get() const
    {
        std::vector<std::pair<ItemID, int>> result;
        for (const Row& row : rows)
        {
            if (row.ticked->isChecked())
                result.push_back({row.id, row.number->value()});
        }
        return result;
    }

private:
    struct Row
    {
        ItemID id;
        QCheckBox* ticked;
        QSpinBox* number;
    };

    void AddRow(const Item& item)
    {
        Row row;
        row.id = item.GetID();
        row.ticked = new QCheckBox(ToQt(item.GetName()));
        row.ticked->setIcon(IconFor(item));
        row.ticked->setIconSize({24, 24});
        row.number = MakeNumberField(minimum, maximum, proposed(item));
        row.number->setSuffix(suffix);
        row.number->setEnabled(false);
        connect(row.ticked, &QCheckBox::toggled, row.number, &QWidget::setEnabled);

        QHBoxLayout* line = new QHBoxLayout;
        line->addWidget(row.ticked, 1);
        line->addWidget(row.number);
        lines->addLayout(line);
        rows.push_back(row);
    }

    int minimum;
    int maximum;
    QString suffix;
    std::function<int(const Item&)> proposed;
    QVBoxLayout* lines = nullptr;
    std::vector<Row> rows;
};

// ---- Biome ----

static std::unique_ptr<Biome> MakeBiome(BiomeKind kind, const std::string& name, const Area& area)
{
    switch (kind)
    {
    case BiomeKind::FOREST: return std::make_unique<Forest>(name, area);
    case BiomeKind::MOUNTAINS: return std::make_unique<Mountains>(name, area);
    case BiomeKind::CAVES: return std::make_unique<Caves>(name, area);
    case BiomeKind::JUNGLE: return std::make_unique<Jungle>(name, area);
    case BiomeKind::DESERT: return std::make_unique<Desert>(name, area);
    case BiomeKind::SNOW: return std::make_unique<Snow>(name, area);
    case BiomeKind::PLAINS: return std::make_unique<Plains>(name, area);
    case BiomeKind::SWAMP: return std::make_unique<Swamp>(name, area);
    case BiomeKind::COAST: return std::make_unique<Coast>(name, area);
    case BiomeKind::VOLCANIC: return std::make_unique<Volcanic>(name, area);
    }
    throw std::invalid_argument("Unknown biome");
}

bool AddBiomeForm(QWidget* parent, Campaign& campaign, const std::vector<Coordinate>& outline, bool behind)
{
    const std::vector<std::unique_ptr<Biome>>& biomes = campaign.GetMap().GetBiomes();

    QComboBox* use = new QComboBox;   // a drawing can also replace the shape of a biome you already have
    use->addItem("A new biome");
    for (const std::unique_ptr<Biome>& b : biomes)
        use->addItem("The new shape of " + ToQt(b->GetName()));
    QComboBox* kind = MakeEnumBox(BiomeKind::VOLCANIC);
    QLineEdit* name = new QLineEdit;

    QFormLayout* form = new QFormLayout(new QWidget);
    if (!biomes.empty())
        form->addRow("Your drawing is", use);
    form->addRow("Kind", kind);
    form->addRow("Name", name);
    QObject::connect(use, &QComboBox::currentIndexChanged, form, [=](int row)
    {
        form->setRowVisible(kind, row == 0);
        form->setRowVisible(name, row == 0);
    });

    const bool ok = RunForm(parent, "Add biome", form, [&]()
    {
        if (use->currentIndex() == 0)
        {
            // Any area will do here, SetOutline gives it the real one
            std::unique_ptr<Biome> biome = MakeBiome(PickedEnum<BiomeKind>(kind), ReadName(name), Area({0, 1}, {1, 0}));
            biome->SetOutline(outline);
            const Biome& added = campaign.GetMap().AddBiome(std::move(biome));
            if (behind)
                campaign.GetMap().MoveToBack(added);
            return;
        }

        Biome& biome = *biomes[use->currentIndex() - 1];
        const std::vector<Coordinate> oldOutline = biome.GetOutline();
        biome.SetOutline(outline);
        for (const POI* poi : campaign.GetMap().GetPlacesInside(nullptr))
        {
            if (poi->GetBiome() == &biome && !biome.Contains(poi->GetCoordinates()))
            {
                biome.SetOutline(oldOutline);
                throw std::logic_error(poi->GetName() + " would lie outside the new shape, move it first");
            }
        }
        if (behind)
            campaign.GetMap().MoveToBack(biome);
    });
    if (biomes.empty())
        delete use;   // it was never put in the form
    return ok;
}

static std::string RandomBiomeName(BiomeKind kind)
{
    static const std::vector<const char*> FIRST = {"Whispering", "Silent", "Misty", "Ancient", "Broken", "Golden", "Forgotten",
                                                   "Howling", "Crimson", "Lonely", "Shimmering", "Cursed", "Windy", "Hidden"};
    std::string last = ToString(kind);
    switch (kind)
    {
    case BiomeKind::FOREST: last = "Woods"; break;
    case BiomeKind::DESERT: last = "Sands"; break;
    case BiomeKind::SNOW: last = "Tundra"; break;
    case BiomeKind::COAST: last = "Shore"; break;
    case BiomeKind::VOLCANIC: last = "Ashlands"; break;
    default: break;   // the others sound fine: "Misty Swamp"
    }
    return std::string(FIRST[QRandomGenerator::global()->bounded(static_cast<int>(FIRST.size()))]) + " " + last;
}

bool GenerateBiomesForm(QWidget* parent, Campaign& campaign)
{
    Map& map = campaign.GetMap();
    const bool replaces = !map.GetBiomes().empty();

    QSpinBox* amount = new QSpinBox;
    amount->setRange(2, 20);
    amount->setValue(6);
    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("How many biomes?", amount);
    if (replaces)
        form->addRow(new QLabel("They replace the ones you have now, your places stay."));
    if (!RunForm(parent, "Random biomes", form, []() {}))
        return false;
    const int count = amount->value();

    std::vector<const Biome*> old;
    for (const std::unique_ptr<Biome>& b : map.GetBiomes())
        old.push_back(b.get());

    for (const std::vector<Coordinate>& outline : MakeRandomOutlines(count))
    {
        const BiomeKind kind = static_cast<BiomeKind>(
            QRandomGenerator::global()->bounded(static_cast<int>(BiomeKind::VOLCANIC) + 1));
        std::unique_ptr<Biome> biome = MakeBiome(kind, RandomBiomeName(kind), Area({0, 1}, {1, 0}));
        biome->SetOutline(outline);
        map.AddBiome(std::move(biome));
    }

    // The new biomes are on top, so every place gets the new one it lies in
    for (POI* poi : map.GetPlacesInside(nullptr))
        poi->MoveTo(poi->GetCoordinates(), map.GetBiomeAt(poi->GetCoordinates()));
    for (const Biome* b : old)
    {
        for (POI* poi : map.GetPlacesInside(nullptr))
        {
            if (poi->GetBiome() == b)   // it lies right on the edge of the map, outside every new biome
                poi->MoveTo(poi->GetCoordinates(), map.GetBiomes().back().get());
        }
        map.RemoveBiome(*b);
    }
    return true;
}

// The item "Map of <land>", which can reveal the places in it. Makes it if it isn't there yet.
static const Item& GetLandMap(Campaign& campaign, const std::string& land)
{
    const std::string name = "Map of " + land;
    for (const std::unique_ptr<Item>& item : campaign.GetItems())
    {
        if (item->GetName() == name)
            return *item;
    }
    std::unique_ptr<Material> map = std::make_unique<Material>(campaign.NextItemID());
    map->SetName(name);
    map->SetDesc("An old map. Somebody marked places on it that most people forgot.");
    map->SetIcon("map");
    map->SetCategory(MaterialCategory::OTHER);
    map->SetRarity(MaterialRarity::RARE);
    map->SetValue(10);
    return campaign.AddItem(std::move(map));
}

void BiomeDetailsForm(QWidget* parent, Campaign& campaign, Biome& biome)
{
    QLineEdit* name = new QLineEdit(ToQt(biome.GetName()));
    QComboBox* places = new QComboBox;
    places->addItems({"Leave them as they are", "Show them all from the start", "Hide them until the players find a map of this land"});
    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Name", name);
    form->addRow("The places here", places);

    // Own land: its own name, how slow it is and how dangerous
    QLineEdit* ownKind = nullptr;
    QDoubleSpinBox* travelCost = nullptr;
    QSpinBox* danger = nullptr;
    if (campaign.IsCustom())
    {
        ownKind = new QLineEdit(ToQt(biome.GetOwnKindName()));
        ownKind->setPlaceholderText(ToQt(ToString(biome.GetKind())));
        form->addRow("Own kind of land", ownKind);
        travelCost = new QDoubleSpinBox;
        travelCost->setRange(0.1, 100);
        travelCost->setSingleStep(0.1);
        travelCost->setValue(biome.TravelCost());
        form->addRow("Travel time (1 = normal)", travelCost);
        danger = MakeNumberField(0, 100, qRound(biome.Danger() * 100));
        danger->setSuffix("%");
        form->addRow("Chance of an encounter", danger);
    }

    bool isNewMap = false;
    RunForm(parent, "Details of " + ToQt(biome.GetName()), form, [&]()
    {
        biome.SetName(ReadName(name));
        if (ownKind != nullptr)
        {
            // Only remember a number that differs from what the kind already does
            std::optional<float> ownCost;
            std::optional<float> ownDanger;
            if (std::abs(travelCost->value() - biome.TravelCostMultiplier()) > 0.01)
                ownCost = static_cast<float>(travelCost->value());
            if (danger->value() != qRound(biome.EncounterChance() * 100))
                ownDanger = danger->value() / 100.0f;
            biome.SetOwnKind(ownKind->text().trimmed().toStdString(), ownCost, ownDanger);
        }
        for (POI* p : campaign.GetMap().GetPlacesInside(nullptr))
        {
            if (p->GetBiome() != &biome || p->GetKind() == POIKind::ENEMIES || p == campaign.GetPartyPlace())
                continue;   // the players know the place where they start
            if (places->currentIndex() == 1)
                p->Reveal();
            else if (places->currentIndex() == 2)
            {
                p->HideUntilItem(GetLandMap(campaign, biome.GetName()).GetID());
                isNewMap = true;
            }
        }
    }, "Save details");
    if (isNewMap)
        ShowMessage(parent, "Hidden", "The places are hidden until the players have the item \"Map of " + ToQt(biome.GetName())
                                          + "\". It is on the tab Treasure now. Don't forget to put it in a place, or let a monster drop it.");
}

// ---- Point of interest ----

static QStringList GroupNames(const Campaign& campaign)
{
    QStringList names;
    for (const std::unique_ptr<EnemyGroup>& g : campaign.GetGroups())
        names.append(ToQt(g->GetName()) + " (" + QString::number(g->CountEnemies()) + " enemies)");
    return names;
}

// The groups first, then the enemies: who can stand on the map
static QStringList FoeNames(const Campaign& campaign)
{
    return GroupNames(campaign) + CharacterNames(campaign, true);
}

bool AddPoiForm(QWidget* parent, Campaign& campaign, Coordinate position, const POI* outer)
{
    const Biome* biome = outer == nullptr ? campaign.GetMap().GetBiomeAt(position) : nullptr;
    if (outer == nullptr && biome == nullptr)
    {
        ShowError(parent, "There is no biome here. Click inside a biome, or draw one first.");
        return false;
    }

    // On the map of the world you put cities and so on, inside a place its rooms and buildings.
    // A shop or enemies can stand on both, they are always the last rows.
    QComboBox* kind = outer == nullptr ? MakeEnumBox(POIKind::DUNGEON) : MakeEnumBox(InteriorKind::CELLAR);
    for (int i = 0; i < kind->count(); i++)
        kind->setItemIcon(i, StandardIcon(kind->itemText(i).toLower().toStdString()));
    const int shopRow = kind->count();
    kind->addItem(StandardIcon("shop"), "Shop");
    const int enemiesRow = kind->count();
    kind->addItem(StandardIcon("enemy"), "Enemies");
    QLineEdit* name = new QLineEdit;

    QComboBox* foe = new QComboBox;
    foe->addItems(FoeNames(campaign));
    QWidget* newFoe = new QWidget;
    QHBoxLayout* newButtons = new QHBoxLayout(newFoe);
    newButtons->setContentsMargins(0, 0, 0, 0);
    auto addNewButton = [&](const QString& text, bool (*openForm)(QWidget*, Campaign&), auto rowOfNew)
    {
        QPushButton* button = new QPushButton(text);
        button->setAutoDefault(false);
        QObject::connect(button, &QPushButton::clicked, button, [&campaign, button, foe, openForm, rowOfNew]()
        {
            if (!openForm(button, campaign))
                return;
            foe->clear();
            foe->addItems(FoeNames(campaign));
            foe->setCurrentIndex(rowOfNew());
        });
        newButtons->addWidget(button);
    };
    addNewButton("New enemy", &AddEnemyForm, [foe]() { return foe->count() - 1; });
    addNewButton("New group", &AddGroupForm, [&campaign]() { return static_cast<int>(campaign.GetGroups().size()) - 1; });

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow(outer == nullptr ? "Biome" : "Inside",
                 new QLabel(ToQt(outer == nullptr ? biome->GetName() : outer->GetName())));
    form->addRow("Kind", kind);
    form->addRow("Name", name);
    form->addRow("Who", foe);
    form->addRow("", newFoe);
    auto showFields = [=]()
    {
        const bool enemies = kind->currentIndex() == enemiesRow;
        form->setRowVisible(name, !enemies);
        form->setRowVisible(foe, enemies);
        form->setRowVisible(newFoe, enemies);
    };
    QObject::connect(kind, &QComboBox::currentIndexChanged, form, showFields);
    showFields();

    POI* added = nullptr;
    const bool ok = RunForm(parent, "Add to the map, step 1 of 2: general", form, [&]()
    {
        std::unique_ptr<POI> poi;
        if (kind->currentIndex() == enemiesRow)
        {
            const int row = foe->currentIndex();
            if (row < 0)
                throw std::invalid_argument("There are no enemies yet. Make one with the button.");

            const int groupCount = static_cast<int>(campaign.GetGroups().size());
            if (row < groupCount)
            {
                const EnemyGroup& group = *campaign.GetGroups()[row];
                poi = std::make_unique<EnemySpot>(group.GetName(), position, biome);
                poi->AddGroup(group);
                poi->SetIcon(group.GetMembers().front().enemy->GetInfo().icon);
            }
            else
            {
                Enemy& enemy = static_cast<Enemy&>(*GetCharacters(campaign, true)[row - groupCount]);
                poi = std::make_unique<EnemySpot>(enemy.GetInfo().name, position, biome);
                poi->AddEnemy(enemy);
                poi->SetIcon(enemy.GetInfo().icon);
            }
            poi->SetParent(outer);
        }
        else if (kind->currentIndex() == shopRow)
        {
            poi = std::make_unique<Shop>(ReadName(name), position, biome);
            poi->SetParent(outer);
        }
        else if (outer != nullptr)
            poi = std::make_unique<Interior>(ReadName(name), position, outer, PickedEnum<InteriorKind>(kind));
        else
        {
            const std::string poiName = ReadName(name);
            switch (PickedEnum<POIKind>(kind))
            {
            case POIKind::CITY: poi = std::make_unique<City>(poiName, position, biome); break;
            case POIKind::CASTLE: poi = std::make_unique<Castle>(poiName, position, biome); break;
            default: poi = std::make_unique<Dungeon>(poiName, position, biome); break;
            }
        }
        added = &campaign.GetMap().AddPoi(std::move(poi));
    }, "Next");

    if (ok)
        PoiDetailsForm(parent, campaign, *added);
    return ok;
}

// One text on every line, without the empty lines
static std::vector<std::string> ReadLines(const QPlainTextEdit* field)
{
    std::vector<std::string> lines;
    for (const QString& line : field->toPlainText().split('\n'))
    {
        if (!line.trimmed().isEmpty())
            lines.push_back(line.trimmed().toStdString());
    }
    return lines;
}

static QString ToLines(const std::vector<std::string>& texts)
{
    QStringList lines;
    for (const std::string& text : texts)
        lines.append(ToQt(text));
    return lines.join("\n");
}

// The puzzle of a place. Only shows the fields that the chosen kind of puzzle needs.
class PuzzleField : public QWidget
{
public:
    explicit PuzzleField(const std::optional<Puzzle>& puzzle)
    {
        kind = new QComboBox;
        kind->addItem("No puzzle");
        for (int i = 0; i <= static_cast<int>(PuzzleKind::MOSAIC); i++)
            kind->addItem(ToQt(ToString(static_cast<PuzzleKind>(i))));
        story = MakeField("What the players see and read");
        hint = MakeField("For who looks closely, may be empty");
        answers = MakeField("");
        pieces = MakeField("Everything they can choose, one on each line. A piece with the name of an icon, such as Skeleton, also shows it.");
        size = MakeNumberField(2, 6, 3);
        pictureButton = new QPushButton("Choose a picture");
        pictureButton->setAutoDefault(false);
        connect(pictureButton, &QPushButton::clicked, this, [this]()
        {
            const QString chosen = UploadPicture(this);
            if (chosen.isEmpty())
                return;
            picture = chosen.toStdString();
            pictureButton->setText(chosen);
        });

        if (puzzle)
        {
            kind->setCurrentIndex(static_cast<int>(puzzle->GetKind()) + 1);
            story->setPlainText(ToQt(puzzle->GetStory()));
            hint->setPlainText(ToQt(puzzle->GetHint()));
            answers->setPlainText(ToLines(puzzle->GetAnswers()));
            pieces->setPlainText(ToLines(puzzle->GetPieces()));
            size->setValue(puzzle->GetSize());
            picture = puzzle->GetPicture();
            if (!picture.empty())
                pictureButton->setText(ToQt(picture));
        }

        form = new QFormLayout(this);
        form->addRow("Kind", kind);
        form->addRow("Story", story);
        form->addRow("Hint", hint);
        form->addRow("Pieces", pieces);
        form->addRow("Answer", answers);
        form->addRow("On each side", size);
        form->addRow("Picture", pictureButton);
        connect(kind, &QComboBox::currentIndexChanged, this, &PuzzleField::ShowFields);
        ShowFields();
    }

    std::optional<Puzzle> GetPuzzle() const
    {
        if (kind->currentIndex() == 0)
            return std::nullopt;
        Puzzle puzzle(static_cast<PuzzleKind>(kind->currentIndex() - 1));
        puzzle.SetStory(story->toPlainText().trimmed().toStdString());
        puzzle.SetHint(hint->toPlainText().trimmed().toStdString());
        puzzle.SetAnswers(ReadLines(answers));
        puzzle.SetPieces(ReadLines(pieces));
        puzzle.SetSize(size->value());
        puzzle.SetPicture(picture);
        return puzzle;
    }

private:
    static QPlainTextEdit* MakeField(const QString& help)
    {
        QPlainTextEdit* field = new QPlainTextEdit;
        field->setPlaceholderText(help);
        field->setFixedHeight(48);
        field->setTabChangesFocus(true);
        return field;
    }

    void ShowFields()
    {
        const bool any = kind->currentIndex() > 0;
        const PuzzleKind now = static_cast<PuzzleKind>(kind->currentIndex() - 1);
        const bool isGrid = now == PuzzleKind::LIGHTS || now == PuzzleKind::MOSAIC;
        form->setRowVisible(story, any);
        form->setRowVisible(hint, any);
        form->setRowVisible(answers, any && !isGrid);
        form->setRowVisible(pieces, any && !isGrid && now != PuzzleKind::RIDDLE);
        form->setRowVisible(size, any && isGrid);
        form->setRowVisible(pictureButton, any && now == PuzzleKind::MOSAIC);
        answers->setPlaceholderText(now == PuzzleKind::RIDDLE ? "Every answer that is right, one on each line"
                                                              : "The right pieces from first to last, one on each line");
    }

    QFormLayout* form = nullptr;
    QComboBox* kind = nullptr;
    QPlainTextEdit* story = nullptr;
    QPlainTextEdit* hint = nullptr;
    QPlainTextEdit* answers = nullptr;
    QPlainTextEdit* pieces = nullptr;
    QSpinBox* size = nullptr;
    QPushButton* pictureButton = nullptr;
    std::string picture;
};

void PoiDetailsForm(QWidget* parent, Campaign& campaign, POI& poi)
{
    QFormLayout* form = new QFormLayout(new QWidget);
    QLineEdit* name = new QLineEdit(ToQt(poi.GetName()));
    form->addRow("Name", name);
    QLineEdit* ownKind = nullptr;   // own kind of place, only in a custom campaign
    QComboBox* rest = nullptr;
    if (campaign.IsCustom())
    {
        ownKind = new QLineEdit(ToQt(poi.GetOwnKindName()));
        ownKind->setPlaceholderText(ToQt(ToString(poi.GetKind())) + ", or for example Wizard tower");
        form->addRow("Own kind of place", ownKind);
        rest = new QComboBox;
        rest->addItems({"As usual for this kind", "You can rest when there are no enemies", "You can never rest here"});
        if (poi.GetOwnSafeToRest())
            rest->setCurrentIndex(*poi.GetOwnSafeToRest() ? 1 : 2);
        form->addRow("Resting", rest);
    }
    // A shop only gets the picture of a kind of shop, or one that the creator uploads
    std::vector<std::pair<QString, QString>> choices;
    if (poi.GetKind() == POIKind::SHOP)
        choices = {{"shop", "General store"}, {"anvil", "Blacksmith"}, {"sword", "Weaponsmith"},
                   {"feather-bow", "Bow maker"}, {"herbs", "Herbalist"}, {"moon-staff", "Magic shop"}};
    IconField* icon = new IconField(poi.GetIcon(), IconFor(poi), nullptr, choices);
    form->addRow("Icon", icon);
    QPlainTextEdit* description = new QPlainTextEdit(ToQt(poi.GetDescription()));
    description->setPlaceholderText("What the players read when they get here. If you leave it empty: " + ToQt(LookOf(&poi, poi.GetBiome())));
    description->setFixedHeight(80);
    form->addRow("Description", description);

    // Hidden places. The list of quests or items only shows when it is needed.
    QComboBox* hidden = MakeEnumBox(HiddenUntil::TOLD);
    hidden->setCurrentIndex(static_cast<int>(poi.GetHiddenUntil()));
    if (poi.GetParent() != nullptr)
        hidden->setItemText(static_cast<int>(HiddenUntil::EXPLORED), "Hidden until they search " + ToQt(poi.GetParent()->GetName()));
    QComboBox* revealQuest = new QComboBox;
    for (const std::unique_ptr<Quest>& q : campaign.GetQuests())
    {
        revealQuest->addItem(ToQt(q->GetTitle()));
        if (q.get() == poi.GetRevealQuest())
            revealQuest->setCurrentIndex(revealQuest->count() - 1);
    }
    QComboBox* revealItem = new QComboBox;
    auto addRevealItem = [revealItem](const Item& item) { revealItem->addItem(ToQt(item.GetName()), item.GetID()); };
    for (const Item* item : GetSortedItems(campaign))
        addRevealItem(*item);
    revealItem->setCurrentIndex(std::max(0, revealItem->findData(poi.GetRevealItem())));
    QComboBox* revealPlace = new QComboBox;
    std::vector<const POI*> puzzlePlaces;
    for (const POI* p : GetSortedPlaces(campaign))
    {
        if (!p->GetPuzzle() || p == &poi)
            continue;
        puzzlePlaces.push_back(p);
        revealPlace->addItem(ToQt(p->GetName()));
        if (p == poi.GetRevealPlace())
            revealPlace->setCurrentIndex(revealPlace->count() - 1);
    }
    QWidget* itemRow = new QWidget;
    QHBoxLayout* itemLayout = new QHBoxLayout(itemRow);
    itemLayout->setContentsMargins(0, 0, 0, 0);
    QPushButton* newMap = new QPushButton("New map");
    newMap->setAutoDefault(false);
    newMap->setToolTip("Makes an item: a map of the land around this place");
    itemLayout->addWidget(revealItem, 1);
    itemLayout->addWidget(newMap);
    form->addRow("On the map", hidden);
    form->addRow("Which quest", revealQuest);
    form->addRow("Which item", itemRow);
    form->addRow("The puzzle in", revealPlace);
    auto showReveal = [=]()
    {
        form->setRowVisible(revealQuest, hidden->currentIndex() == static_cast<int>(HiddenUntil::QUEST));
        form->setRowVisible(itemRow, hidden->currentIndex() == static_cast<int>(HiddenUntil::ITEM));
        form->setRowVisible(revealPlace, hidden->currentIndex() == static_cast<int>(HiddenUntil::PUZZLE));
    };
    QObject::connect(hidden, &QComboBox::currentIndexChanged, form, showReveal);
    showReveal();

    // Each kind of place has its own fields, the others stay null
    QSpinBox* number = nullptr;   // population, guards or difficulty
    QComboBox* ruler = nullptr;
    ItemNumberField* wares = nullptr;   // what a shop sells

    switch (poi.GetKind())
    {
    case POIKind::CITY:
        number = MakeNumberField(0, 10000000, static_cast<City&>(poi).GetPopulation());
        form->addRow("Population", number);
        break;
    case POIKind::CASTLE:
    {
        const Castle& castle = static_cast<Castle&>(poi);
        number = MakeNumberField(0, 100000, castle.GetGuardCount());
        form->addRow("Guards", number);
        ruler = new QComboBox;
        ruler->addItem("None");
        for (const Character* c : GetCharacters(campaign, false))
        {
            ruler->addItem(ToQt(c->GetInfo().name));
            if (c == castle.GetRuler())
                ruler->setCurrentIndex(ruler->count() - 1);
        }
        form->addRow("Ruler", ruler);
        break;
    }
    case POIKind::DUNGEON:
    {
        const Dungeon& dungeon = static_cast<Dungeon&>(poi);
        number = MakeNumberField(1, 30, dungeon.GetDifficulty());
        form->addRow("Difficulty", number);
        break;
    }
    case POIKind::SHOP:
    {
        std::vector<std::pair<ItemID, int>> current;
        for (const Ware& w : static_cast<Shop&>(poi).GetWares())
            current.push_back({w.item, w.price});
        wares = new ItemNumberField(campaign, current, 0, 1000000, " gold", &BuyPrice);
        form->addRow("For sale", wares);
        break;
    }
    case POIKind::INTERIOR:
    case POIKind::ENEMIES:
        break;   // no fields of their own
    }

    TickList* residents = nullptr;
    residents = new TickList("New NPC", [&]() { return CharacterNames(campaign, false); }, [&]()
    {
        if (!AddNpcForm(residents, campaign))
            return false;
        if (ruler != nullptr)   // the new NPC can also be the ruler
            ruler->addItem(CharacterNames(campaign, false).last());
        return true;
    });
    const std::vector<Character*> npcs = GetCharacters(campaign, false);
    for (const NPC* resident : poi.GetResidents())
        residents->Tick(static_cast<int>(std::find(npcs.begin(), npcs.end(), resident) - npcs.begin()));

    TickList* enemies = nullptr;
    enemies = new TickList("New enemy", [&]() { return CharacterNames(campaign, true); },
                           [&]() { return AddEnemyForm(enemies, campaign); });
    const std::vector<Character*> foes = GetCharacters(campaign, true);
    for (int i = 0; i < static_cast<int>(foes.size()); i++)
    {
        if (std::find(poi.GetEnemies().begin(), poi.GetEnemies().end(), foes[i]) != poi.GetEnemies().end())
            enemies->Tick(i);
    }

    const std::vector<std::unique_ptr<EnemyGroup>>& allGroups = campaign.GetGroups();
    TickList* groups = nullptr;
    groups = new TickList("New group", [&]() { return GroupNames(campaign); }, [&]() { return AddGroupForm(groups, campaign); });
    for (int i = 0; i < static_cast<int>(allGroups.size()); i++)
    {
        if (std::find(poi.GetGroups().begin(), poi.GetGroups().end(), allGroups[i].get()) != poi.GetGroups().end())
            groups->Tick(i);
    }

    DropsField* drops = new DropsField(campaign, poi.GetDrops());
    QObject::connect(newMap, &QPushButton::clicked, form, [&campaign, &poi, revealItem, addRevealItem]()
    {
        const Item& item = GetLandMap(campaign, poi.GetBiome() != nullptr ? poi.GetBiome()->GetName() : poi.GetName());
        if (revealItem->findData(item.GetID()) < 0)
            addRevealItem(item);
        revealItem->setCurrentIndex(revealItem->findData(item.GetID()));
    });

    // On tabs, because together they are higher than the screen
    QTabWidget* inside = new QTabWidget;
    inside->setMinimumWidth(500);
    inside->addTab(residents, "NPCs");
    inside->addTab(enemies, "Enemies");
    inside->addTab(groups, "Enemy groups");
    inside->addTab(drops, "Items to find");
    PuzzleField* puzzle = new PuzzleField(poi.GetPuzzle());
    inside->addTab(puzzle, "Puzzle");
    form->addRow(inside);

    RunForm(parent, "Details of " + ToQt(poi.GetName()), form, [&]()
    {
        poi.SetName(ReadName(name));
        if (ownKind != nullptr)
        {
            std::optional<bool> safe;
            if (rest->currentIndex() > 0)
                safe = rest->currentIndex() == 1;
            poi.SetOwnKind(ownKind->text().trimmed().toStdString(), safe);
        }
        poi.SetPuzzle(puzzle->GetPuzzle());

        // Ask again, because new ones may have been made from this form
        const std::vector<Character*> allNpcs = GetCharacters(campaign, false);
        const std::vector<Character*> allEnemies = GetCharacters(campaign, true);

        switch (poi.GetKind())
        {
        case POIKind::CITY:
            static_cast<City&>(poi).SetPopulation(number->value());
            break;
        case POIKind::CASTLE:
        {
            Castle& castle = static_cast<Castle&>(poi);
            castle.SetGuardCount(number->value());
            const int row = ruler->currentIndex();
            castle.SetRuler(row > 0 ? static_cast<NPC*>(allNpcs[row - 1]) : nullptr);
            break;
        }
        case POIKind::DUNGEON:
        {
            Dungeon& dungeon = static_cast<Dungeon&>(poi);
            dungeon.SetDifficulty(number->value());
            break;
        }
        case POIKind::SHOP:
            {
            std::vector<Ware> sold;
            for (const auto& [id, price] : wares->Get())
                sold.push_back({id, price});
            static_cast<Shop&>(poi).SetWares(sold);
        }
            break;
        case POIKind::INTERIOR:
        case POIKind::ENEMIES:
            break;
        }

        switch (PickedEnum<HiddenUntil>(hidden))
        {
        case HiddenUntil::VISIBLE: poi.Reveal(); break;
        case HiddenUntil::EXPLORED: poi.HideUntilExplored(); break;
        case HiddenUntil::TOLD: poi.HideUntilTold(); break;
        case HiddenUntil::QUEST:
            if (revealQuest->currentIndex() < 0)
                throw std::invalid_argument("There are no quests yet. Make one on the tab Quests first.");
            poi.HideUntilQuest(*campaign.GetQuests()[revealQuest->currentIndex()]);
            break;
        case HiddenUntil::ITEM:
            if (revealItem->currentIndex() < 0)
                throw std::invalid_argument("Pick an item, or make a map with the button");
            poi.HideUntilItem(revealItem->currentData().toInt());
            break;
        case HiddenUntil::PUZZLE:
            if (revealPlace->currentIndex() < 0)
                throw std::invalid_argument("There is no other place with a puzzle yet. Give one a puzzle first.");
            poi.HideUntilPuzzle(*puzzlePlaces[revealPlace->currentIndex()]);
            break;
        }

        poi.SetIcon(icon->GetIconName());
        poi.SetDescription(description->toPlainText().trimmed().toStdString());
        for (int i = 0; i < static_cast<int>(allEnemies.size()); i++)
        {
            Enemy& enemy = static_cast<Enemy&>(*allEnemies[i]);
            if (enemies->IsTicked(i))
                poi.AddEnemy(enemy);
            else
                poi.RemoveEnemy(enemy);
        }
        for (int i = 0; i < static_cast<int>(allGroups.size()); i++)
        {
            if (groups->IsTicked(i))
                poi.AddGroup(*allGroups[i]);
            else
                poi.RemoveGroup(*allGroups[i]);
        }
        for (int i = 0; i < static_cast<int>(allNpcs.size()); i++)
        {
            NPC& npc = static_cast<NPC&>(*allNpcs[i]);
            if (residents->IsTicked(i))
                poi.AddResident(npc);
            else
                poi.RemoveResident(npc);
        }
        poi.SetDrops(drops->GetDrops());
    }, "Save details");
}

// ---- NPC ----

static QComboBox* MakeRoleBox(const Campaign& campaign)
{
    QComboBox* role = new QComboBox;
    for (const std::string& r : DefaultNpcRoles())
        role->addItem(ToQt(r));
    role->setEditable(campaign.IsCustom());   // a custom campaign can have its own roles
    return role;
}

// The dropdown shows this text, also when it isn't one of the options
static void SetText(QComboBox* box, const QString& text)
{
    if (box->findText(text) == -1)
        box->addItem(text);
    box->setCurrentIndex(box->findText(text));
}

bool AddNpcForm(QWidget* parent, Campaign& campaign)
{
    QLineEdit* name = new QLineEdit;
    QSpinBox* age = MakeNumberField(0, 1000, 30);
    QComboBox* race = MakeEnumBox(CharacterRace::TIEFLING);
    QComboBox* characterClass = MakeEnumBox(CharacterClass::WIZARD);
    QComboBox* role = MakeRoleBox(campaign);
    QComboBox* attitude = MakeEnumBox(CharacterAttitude::HOSTILE);

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Name", name);
    form->addRow("Age", age);
    form->addRow("Race", race);
    form->addRow("Class", characterClass);
    form->addRow("Role", role);
    form->addRow("Attitude", attitude);

    NPC* added = nullptr;
    const bool ok = RunForm(parent, "Add NPC, step 1 of 2: general", form, [&]()
    {
        const std::string npcName = ReadName(name);   // checked before the NPC is made

        NPC& npc = campaign.CreateNPC(PickedEnum<CharacterRace>(race), PickedEnum<CharacterClass>(characterClass));
        npc.SetName(npcName);
        npc.SetAge(age->value());
        npc.SetRole(role->currentText().toStdString());
        npc.SetAttitude(PickedEnum<CharacterAttitude>(attitude));
        added = &npc;
    }, "Next");

    if (ok)
        NpcDetailsForm(parent, campaign, *added);
    return ok;
}

// What the players can ask an NPC: a list with buttons to add, change and remove a question
class TopicsField : public QWidget
{
public:
    TopicsField(const Campaign& campaign, const std::vector<Topic>& current)
        : campaign(campaign), topics(current)
    {
        list = new QListWidget;
        list->setMaximumHeight(110);
        QPushButton* add = new QPushButton("New question");
        QPushButton* change = new QPushButton("Change");
        QPushButton* remove = new QPushButton("Remove");
        QHBoxLayout* buttons = new QHBoxLayout;
        for (QPushButton* button : {add, change, remove})
        {
            button->setAutoDefault(false);
            buttons->addWidget(button);
        }
        connect(add, &QPushButton::clicked, this, [this]()
        {
            Topic topic;
            if (Edit(topic))
                topics.push_back(topic);
            Show();
        });
        connect(change, &QPushButton::clicked, this, [this]()
        {
            if (list->currentRow() >= 0)
                Edit(topics[list->currentRow()]);
            Show();
        });
        connect(remove, &QPushButton::clicked, this, [this]()
        {
            if (list->currentRow() >= 0)
                topics.erase(topics.begin() + list->currentRow());
            Show();
        });
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->addWidget(list);
        layout->addLayout(buttons);
        Show();
    }

    const std::vector<Topic>& GetTopics() const
    {
        return topics;
    }

private:
    bool Edit(Topic& topic)
    {
        QLineEdit* question = new QLineEdit(ToQt(topic.question));
        question->setPlaceholderText("Such as: What happened to the old mill?");
        QPlainTextEdit* answer = new QPlainTextEdit(ToQt(topic.answer));
        QComboBox* place = new QComboBox;
        place->addItem("Nothing");
        const std::vector<POI*> places = GetSortedPlaces(campaign);
        for (const POI* p : places)
        {
            place->addItem(IconFor(*p), ToQt(p->GetName()));
            if (p == topic.place)
                place->setCurrentIndex(place->count() - 1);
        }
        QFormLayout* form = new QFormLayout(new QWidget);
        form->addRow("Question", question);
        form->addRow("Answer", answer);
        form->addRow("Shows on the map", place);
        QComboBox* skill = MakeEnumBox(Skill::INTIMIDATION);
        skill->insertItem(0, "No roll, they just answer");
        skill->setCurrentIndex(topic.skill ? static_cast<int>(*topic.skill) + 1 : 0);
        QSpinBox* needed = MakeNumberField(1, 30, topic.needed);
        QPlainTextEdit* failure = new QPlainTextEdit(ToQt(topic.failure));
        failure->setPlaceholderText("What they say when the roll fails");
        form->addRow("Skill check", skill);
        form->addRow("Number to reach", needed);
        form->addRow("When it fails", failure);
        return RunForm(this, "Something to ask about", form, [&]()
        {
            Topic filled{question->text().trimmed().toStdString(), answer->toPlainText().trimmed().toStdString(),
                         place->currentIndex() > 0 ? places[place->currentIndex() - 1] : nullptr};
            if (skill->currentIndex() > 0)
            {
                filled.skill = static_cast<Skill>(skill->currentIndex() - 1);
                filled.needed = needed->value();
                filled.failure = failure->toPlainText().trimmed().toStdString();
            }
            if (filled.question.empty() || filled.answer.empty())
                throw std::invalid_argument("Fill in a question and an answer first");
            topic = filled;
        });
    }

    void Show()
    {
        list->clear();
        for (const Topic& topic : topics)
            list->addItem(ToQt(topic.question));
    }

    const Campaign& campaign;
    std::vector<Topic> topics;
    QListWidget* list = nullptr;
};

void NpcDetailsForm(QWidget* parent, Campaign& campaign, NPC& npc)
{
    const std::vector<std::unique_ptr<Quest>>& all = campaign.GetQuests();

    TickList* quests = nullptr;
    quests = new TickList("New quest", [&]()
    {
        QStringList titles;
        for (const std::unique_ptr<Quest>& q : all)
            titles.append(ToQt(q->GetTitle()));
        return titles;
    }, [&]() { return AddQuestForm(quests, campaign); });

    for (int i = 0; i < static_cast<int>(all.size()); i++)
    {
        const std::vector<Quest*>& current = npc.GetQuests();
        if (std::find(current.begin(), current.end(), all[i].get()) != current.end())
            quests->Tick(i);
    }

    QLineEdit* name = new QLineEdit(ToQt(npc.GetInfo().name));
    QSpinBox* age = MakeNumberField(0, 1000, npc.GetInfo().age);
    QSpinBox* health = MakeNumberField(1, 10000, npc.GetMaxHealth());
    QComboBox* role = MakeRoleBox(campaign);
    SetText(role, ToQt(npc.GetRole()));
    QComboBox* attitude = MakeEnumBox(CharacterAttitude::HOSTILE);
    attitude->setCurrentIndex(static_cast<int>(npc.GetAttitude()));

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Name", name);
    IconField* icon = new IconField(npc.GetInfo().icon, IconFor(npc));
    form->addRow("Icon", icon);
    form->addRow("Age", age);
    form->addRow("Health", health);
    form->addRow("Role", role);
    form->addRow("Attitude", attitude);
    QPlainTextEdit* greeting = new QPlainTextEdit(ToQt(npc.GetGreeting()));
    greeting->setPlaceholderText("What they say when the players start talking");
    greeting->setFixedHeight(80);
    form->addRow("Greeting", greeting);
    TopicsField* topics = new TopicsField(campaign, npc.GetTopics());
    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(quests, "Gives quests");
    tabs->addTab(topics, "Questions for them");
    form->addRow(tabs);

    RunForm(parent, "Details of " + ToQt(npc.GetInfo().name), form, [&]()
    {
        npc.SetName(ReadName(name));
        npc.SetIcon(icon->GetIconName());
        npc.SetGreeting(greeting->toPlainText().trimmed().toStdString());
        npc.SetTopics(topics->GetTopics());
        npc.SetAge(age->value());
        npc.SetMaxHealth(health->value());
        npc.SetHealth(health->value());
        npc.SetRole(role->currentText().toStdString());
        npc.SetAttitude(PickedEnum<CharacterAttitude>(attitude));
        npc.SetQuestGiver(true);
        for (int i = 0; i < static_cast<int>(all.size()); i++)
        {
            npc.RemoveQuest(*all[i]);   // first, so a quest never gets in twice
            if (quests->IsTicked(i))
                npc.AddQuest(*all[i]);
        }
        npc.SetQuestGiver(npc.HasQuest());
    }, "Save details");
}

// ---- Enemy ----

// The challenge ratings of the 5e rules
static QComboBox* MakeChallengeBox()
{
    QComboBox* box = new QComboBox;
    for (float cr : {0.125f, 0.25f, 0.5f})
        box->addItem(QString::number(cr), cr);
    for (int cr = 1; cr <= 30; cr++)
        box->addItem(QString::number(cr), static_cast<float>(cr));
    return box;
}

bool AddEnemyForm(QWidget* parent, Campaign& campaign)
{
    const std::vector<DefaultEnemy>& options = DefaultEnemies();

    QComboBox* kind = new QComboBox;
    for (const DefaultEnemy& e : options)
        kind->addItem(StandardIcon(IconNameFor(ToQt(e.name)).toStdString()),
                      ToQt(e.name) + " (challenge " + QString::number(e.challengeRating) + ")");
    if (campaign.IsCustom())
        kind->addItem(StandardIcon("enemy"), "My own enemy");
    QLineEdit* name = new QLineEdit(ToQt(options[0].name));

    // Only for your own enemy
    QComboBox* race = MakeEnumBox(CharacterRace::TIEFLING);
    QComboBox* characterClass = MakeEnumBox(CharacterClass::WIZARD);
    QComboBox* challenge = MakeChallengeBox();
    QSpinBox* health = MakeNumberField(1, 10000, 10);
    QSpinBox* strength = MakeNumberField(1, 30, 10);
    QSpinBox* dexterity = MakeNumberField(1, 30, 10);
    QSpinBox* intelligence = MakeNumberField(1, 30, 10);
    QSpinBox* constitution = MakeNumberField(1, 30, 10);
    QSpinBox* wisdom = MakeNumberField(1, 30, 10);
    QSpinBox* charisma = MakeNumberField(1, 30, 10);
    QComboBox* weapon = new QComboBox;
    weapon->addItem("Bare hands");
    std::vector<const Item*> weapons;
    for (const std::unique_ptr<Item>& item : campaign.GetItems())
    {
        if (item->GetType() == ItemType::WEAPON)
        {
            weapons.push_back(item.get());
            weapon->addItem(ToQt(item->GetName()));
        }
    }

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Enemy", kind);
    form->addRow("Name", name);
    const std::vector<std::pair<QString, QWidget*>> ownFields = {
        {"Race", race}, {"Class", characterClass}, {"Challenge", challenge}, {"Health", health},
        {"Strength", strength}, {"Dexterity", dexterity}, {"Constitution", constitution},
        {"Intelligence", intelligence}, {"Wisdom", wisdom}, {"Charisma", charisma}, {"Weapon", weapon}};
    for (const auto& [label, field] : ownFields)
        form->addRow(label, field);

    auto isOwn = [&]() { return kind->currentIndex() == static_cast<int>(options.size()); };
    auto showKind = [&]()
    {
        name->setText(isOwn() ? "" : ToQt(options[kind->currentIndex()].name));
        for (const auto& [label, field] : ownFields)
            form->setRowVisible(field, isOwn());
    };
    QObject::connect(kind, &QComboBox::currentIndexChanged, form, showKind);
    showKind();

    Enemy* added = nullptr;
    const bool ok = RunForm(parent, "Add enemy, step 1 of 2: general", form, [&]()
    {
        DefaultEnemy option;
        std::unique_ptr<Item> ownWeapon;
        if (isOwn())
        {
            option = {"", PickedEnum<CharacterRace>(race), PickedEnum<CharacterClass>(characterClass),
                      challenge->currentData().toFloat(), health->value(), strength->value(),
                      dexterity->value(), intelligence->value(), ""};
            if (weapon->currentIndex() > 0)
                ownWeapon = weapons[weapon->currentIndex() - 1]->Clone();
        }
        else
        {
            option = options[kind->currentIndex()];
            ownWeapon = CreateDefaultItem(option.weapon, 1);
        }
        const std::string enemyName = ReadName(name);   // checked before the enemy is made

        Enemy& enemy = campaign.CreateEnemy(option.race, option.characterClass);
        const Ruleset& rules = campaign.GetRuleset();
        enemy.SetName(enemyName);
        if (!isOwn())
            enemy.SetIcon(IconNameFor(ToQt(option.name)).toStdString());   // so it stays when the name changes
        enemy.SetChallangeRating(option.challengeRating);
        enemy.SetMaxHealth(option.health);
        enemy.SetHealth(option.health);
        enemy.SetStat(StatType::STRENGTH, option.strength, rules);
        enemy.SetStat(StatType::DEXTERITY, option.dexterity, rules);
        enemy.SetStat(StatType::INTELLIGENCE, option.intelligence, rules);
        if (isOwn())
        {
            enemy.SetStat(StatType::CONSTITUTION, constitution->value(), rules);
            enemy.SetStat(StatType::WISDOM, wisdom->value(), rules);
            enemy.SetStat(StatType::CHARISMA, charisma->value(), rules);
        }
        if (ownWeapon)
            enemy.Equip(enemy.AddCopy(*ownWeapon));
        added = &enemy;
    }, "Next");

    if (ok)
        EnemyDetailsForm(parent, campaign, *added);
    return ok;
}

void EnemyDetailsForm(QWidget* parent, Campaign& campaign, Enemy& enemy)
{
    QLineEdit* name = new QLineEdit(ToQt(enemy.GetInfo().name));
    IconField* icon = new IconField(enemy.GetInfo().icon, IconFor(enemy));
    DropsField* drops = new DropsField(campaign, enemy.GetDrops());

    QFormLayout* fields = new QFormLayout(new QWidget);
    fields->addRow("Name", name);
    fields->addRow("Icon", icon);
    fields->addRow("Drops when defeated", drops);

    // A custom campaign can change everything about an enemy
    QSpinBox* health = nullptr;
    QComboBox* race = nullptr;
    QComboBox* characterClass = nullptr;
    QComboBox* challenge = nullptr;
    std::vector<QSpinBox*> stats;
    std::vector<QCheckBox*> immunities;
    QComboBox* weapon = nullptr;
    std::vector<const Item*> weapons;
    if (campaign.IsCustom())
    {
        weapon = new QComboBox;
        QStringList held;
        for (const ItemID id : enemy.GetLoadout().GetWeapons())
            held.append(ToQt(enemy.GetInventory().GetItem(id)->GetName()));
        weapon->addItem("Keep: " + (held.isEmpty() ? QString("bare hands") : held.join(" and ")));
        weapon->addItem("Bare hands");
        for (const std::unique_ptr<Item>& item : campaign.GetItems())
        {
            if (item->GetType() == ItemType::WEAPON)
            {
                weapons.push_back(item.get());
                weapon->addItem(ToQt(item->GetName()));
            }
        }
        fields->addRow("Weapon", weapon);
        health = MakeNumberField(1, 10000, enemy.GetMaxHealth());
        fields->addRow("Health", health);
        race = MakeChosenBox(CharacterRace::TIEFLING, enemy.GetRace());
        fields->addRow("Race", race);
        characterClass = MakeChosenBox(CharacterClass::WIZARD, enemy.GetCharacterClass());
        fields->addRow("Class", characterClass);
        challenge = MakeChallengeBox();
        for (int i = 0; i < challenge->count(); i++)
        {
            if (challenge->itemData(i).toFloat() == enemy.GetChallangeRating())
                challenge->setCurrentIndex(i);
        }
        fields->addRow("Challenge", challenge);
        for (int i = 0; i <= static_cast<int>(StatType::CHARISMA); i++)
        {
            const StatType stat = static_cast<StatType>(i);
            stats.push_back(MakeNumberField(1, 30, enemy.GetStat(stat)));
            fields->addRow(ToQt(ToString(stat)), stats.back());
        }
        for (int i = 0; i <= static_cast<int>(DamageTypes::TRUE_DAMAGE); i++)
        {
            const DamageTypes damage = static_cast<DamageTypes>(i);
            immunities.push_back(new QCheckBox("Immune to " + ToQt(ToString(damage)).toLower() + " damage"));
            immunities.back()->setChecked(enemy.GetImmunities().count(damage) > 0);
            fields->addRow(immunities.back());
        }
    }
    QFormLayout* form = campaign.IsCustom() ? Scrolling(fields) : fields;

    RunForm(parent, "Details of " + ToQt(enemy.GetInfo().name), form, [&]()
    {
        enemy.SetName(ReadName(name));
        enemy.SetIcon(icon->GetIconName());
        enemy.SetDrops(drops->GetDrops());
        if (!campaign.IsCustom())
            return;
        enemy.SetMaxHealth(health->value());
        enemy.SetHealth(health->value());
        enemy.SetRace(PickedEnum<CharacterRace>(race));
        enemy.SetCharacterClass(PickedEnum<CharacterClass>(characterClass));
        enemy.SetChallangeRating(challenge->currentData().toFloat());
        if (weapon->currentIndex() > 0)   // 0 = keep
        {
            for (const ItemID id : enemy.GetLoadout().GetWeapons())
                enemy.RemoveItem(id);
            if (weapon->currentIndex() > 1)
                enemy.Equip(enemy.AddCopy(*weapons[weapon->currentIndex() - 2]));
        }
        for (std::size_t i = 0; i < stats.size(); i++)
            enemy.SetStat(static_cast<StatType>(i), stats[i]->value(), campaign.GetRuleset());
        for (std::size_t i = 0; i < immunities.size(); i++)
        {
            const DamageTypes damage = static_cast<DamageTypes>(i);
            enemy.RemoveImmunity(damage);
            if (immunities[i]->isChecked())
                enemy.AddImmunity(damage);
        }
    }, "Save details");
}

// ---- Enemy group ----

// Every enemy of the campaign with an amount, 0 = not in the group
class AmountsField : public QWidget
{
public:
    AmountsField(Campaign& campaign, const EnemyGroup* current)
    {
        QWidget* content = new QWidget;
        rows = new QFormLayout(content);
        for (const Character* c : GetCharacters(campaign, true))
        {
            const Enemy& enemy = static_cast<const Enemy&>(*c);
            AddRow(enemy, current != nullptr ? current->GetAmount(enemy) : 0);
        }
        QScrollArea* scroll = new QScrollArea;
        scroll->setWidget(content);
        scroll->setWidgetResizable(true);
        scroll->setMinimumHeight(180);

        QPushButton* button = new QPushButton("New enemy");
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, &campaign]()
        {
            if (AddEnemyForm(this, campaign))   // the new one is last
                AddRow(static_cast<const Enemy&>(*GetCharacters(campaign, true).back()), 1);
        });

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(scroll);
        layout->addWidget(button);
    }

    void Fill(EnemyGroup& group) const
    {
        for (const auto& [enemy, amount] : amounts)
            group.SetAmount(*enemy, amount->value());
    }

    bool IsEmpty() const
    {
        return std::all_of(amounts.begin(), amounts.end(), [](const auto& row) { return row.second->value() == 0; });
    }

private:
    void AddRow(const Enemy& enemy, int amount)
    {
        QSpinBox* box = MakeNumberField(0, 50, amount);
        amounts.push_back({&enemy, box});
        rows->addRow(ToQt(enemy.GetInfo().name), box);
    }

    QFormLayout* rows = nullptr;
    std::vector<std::pair<const Enemy*, QSpinBox*>> amounts;
};

// Add and Details use the same form. 'group' is null when a new one is made.
static bool GroupForm(QWidget* parent, Campaign& campaign, EnemyGroup* group)
{
    QLineEdit* name = new QLineEdit(group != nullptr ? ToQt(group->GetName()) : "");
    AmountsField* amounts = new AmountsField(campaign, group);

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Name", name);
    form->addRow("How many of each", amounts);

    return RunForm(parent, group == nullptr ? "Add enemy group" : "Details of the group", form, [&]()
    {
        const std::string text = ReadName(name);
        if (amounts->IsEmpty())
            throw std::invalid_argument("Put at least one enemy in the group");
        EnemyGroup& g = group != nullptr ? *group : campaign.AddGroup(std::make_unique<EnemyGroup>(text));
        g.SetName(text);
        amounts->Fill(g);
    });
}

bool AddGroupForm(QWidget* parent, Campaign& campaign)
{
    return GroupForm(parent, campaign, nullptr);
}

void GroupDetailsForm(QWidget* parent, Campaign& campaign, EnemyGroup& group)
{
    GroupForm(parent, campaign, &group);
}

// ---- Item ----

// What a potion and the like does: as many effects as the creator wants
class EffectsField : public QWidget
{
public:
    explicit EffectsField(const Consumable* current)
    {
        rows = new QVBoxLayout(this);
        rows->setContentsMargins(0, 0, 0, 0);
        QPushButton* add = new QPushButton("Another effect");
        add->setAutoDefault(false);
        rows->addWidget(add);
        connect(add, &QPushButton::clicked, this, [this]() { AddRow(nullptr); });
        if (current == nullptr)
            AddRow(nullptr);
        else
            for (const std::unique_ptr<Effect>& effect : current->GetEffects())
                AddRow(effect.get());
    }

    void Fill(Consumable& consumable) const
    {
        consumable.ClearEffects();
        for (const Row& row : effects)
        {
            const DiceRoll dice(row.count->value(), static_cast<DiceTypes>(row.die->currentData().toInt()), row.bonus->value());
            switch (row.kind->currentIndex())
            {
            case 0: consumable.AddEffect(std::make_unique<HealEffect>(dice)); break;
            case 1: consumable.AddEffect(std::make_unique<DamageEffect>(dice, PickedEnum<DamageTypes>(row.damage))); break;
            case 2: consumable.AddEffect(std::make_unique<StatModifierEffect>(PickedEnum<StatType>(row.stat), row.amount->value())); break;
            default: break;   // "Nothing" takes the effect away
            }
        }
    }

private:
    struct Row
    {
        QComboBox* kind;
        QSpinBox* count;
        QComboBox* die;
        QSpinBox* bonus;
        QComboBox* damage;
        QComboBox* stat;
        QSpinBox* amount;
    };

    void AddRow(const Effect* effect)
    {
        int kind = 0;
        int count = 1;
        DiceTypes die = DiceTypes::D4;
        int bonus = 0;
        DamageTypes damage = DamageTypes::FIRE;
        StatType stat = StatType::STRENGTH;
        int amount = 1;
        auto takeDice = [&](const DiceRoll& roll)
        {
            count = roll.GetCount();
            die = roll.GetDie();
            bonus = roll.GetBonus();
        };
        if (effect != nullptr && effect->GetKind() == EffectKind::HEAL)
            takeDice(static_cast<const HealEffect*>(effect)->GetRoll());
        else if (effect != nullptr && effect->GetKind() == EffectKind::DAMAGE)
        {
            kind = 1;
            takeDice(static_cast<const DamageEffect*>(effect)->GetRoll());
            damage = static_cast<const DamageEffect*>(effect)->GetDamageType();
        }
        else if (effect != nullptr)
        {
            kind = 2;
            stat = static_cast<const StatModifierEffect*>(effect)->GetStat();
            amount = static_cast<const StatModifierEffect*>(effect)->GetAmount();
        }

        Row row{new QComboBox, MakeNumberField(1, 100, count), MakeDieBox(die), MakeNumberField(-100, 1000, bonus),
                MakeChosenBox(DamageTypes::TRUE_DAMAGE, damage), MakeChosenBox(StatType::CHARISMA, stat),
                MakeNumberField(-30, 30, amount)};
        row.kind->addItems({"Heals", "Does damage", "Changes a stat", "Nothing (remove)"});
        row.kind->setCurrentIndex(kind);

        QWidget* box = new QWidget;
        QVBoxLayout* lines = new QVBoxLayout(box);   // two lines, so it stays narrow
        lines->setContentsMargins(0, 0, 0, 0);
        QHBoxLayout* what = new QHBoxLayout;
        QHBoxLayout* howMuch = new QHBoxLayout;
        for (QWidget* field : std::vector<QWidget*>{row.kind, row.damage, row.stat})
            what->addWidget(field);
        for (QWidget* field : std::vector<QWidget*>{row.count, row.die, row.bonus, row.amount})
            howMuch->addWidget(field);
        lines->addLayout(what);
        lines->addLayout(howMuch);
        auto show = [row]()
        {
            const int picked = row.kind->currentIndex();
            row.count->setVisible(picked < 2);
            row.die->setVisible(picked < 2);
            row.bonus->setVisible(picked < 2);
            row.damage->setVisible(picked == 1);
            row.stat->setVisible(picked == 2);
            row.amount->setVisible(picked == 2);
        };
        connect(row.kind, &QComboBox::currentIndexChanged, box, show);
        rows->insertWidget(rows->count() - 1, box);
        show();
        effects.push_back(row);
    }

    QVBoxLayout* rows = nullptr;
    std::vector<Row> effects;
};

// The fields of an item of your own: what every item has, then what this category has.
// Adding and editing use the same ones. 'current' is null for a new item.
class OwnItemFields
{
public:
    OwnItemFields(QFormLayout* form, ItemType type, const Item* current, const QIcon& typeIcon)
        : form(form), type(type)
    {
        const auto* weapon = dynamic_cast<const Weapon*>(current);
        const auto* armor = dynamic_cast<const Armor*>(current);
        const auto* consumable = dynamic_cast<const Consumable*>(current);
        const auto* equipment = dynamic_cast<const Equipment*>(current);
        const auto* material = dynamic_cast<const Material*>(current);

        name = Add("Name", new QLineEdit(current != nullptr ? ToQt(current->GetName()) : ""));
        icon = Add("Icon", new IconField(current != nullptr ? current->GetIcon() : "",
                                         current != nullptr ? IconFor(*current) : typeIcon));
        description = Add("Description", new QLineEdit(current != nullptr ? ToQt(current->GetDesc()) : ""));
        weight = Add("Weight", new QDoubleSpinBox);   // some default items weigh 0.5
        weight->setRange(0, 1000);
        weight->setValue(current != nullptr ? current->GetWeight() : 1);
        value = Add("Value", new QDoubleSpinBox);
        value->setRange(0, 1000000);
        value->setValue(current != nullptr ? current->GetValue() : 1);

        switch (type)
        {
        case ItemType::WEAPON:
        {
            const DiceRoll damage = weapon != nullptr ? weapon->GetDamage() : DiceRoll(1, DiceTypes::D4);
            diceCount = Add("Number of dice", MakeNumberField(1, 100, damage.GetCount()));
            die = Add("Dice", MakeDieBox(damage.GetDie()));
            bonus = Add("Bonus", MakeNumberField(-100, 1000, damage.GetBonus()));
            damageType = Add("Damage type", MakeChosenBox(DamageTypes::TRUE_DAMAGE,
                             weapon != nullptr ? weapon->GetDamageType() : DamageTypes::BLUDGEONING));
            category = Add("Category", MakeChosenBox(WeaponCategory::MAGIC,
                           weapon != nullptr ? weapon->GetCategory() : WeaponCategory::MELEE));
            range = Add("Range in feet", MakeNumberField(0, 10000, weapon != nullptr ? weapon->GetRange() : 5));
            twoHands = Add("Two-handed", new QCheckBox);
            twoHands->setChecked(weapon != nullptr && weapon->TwoHandsRequired());
            dualWield = Add("Can hold two of them", new QCheckBox);
            dualWield->setChecked(weapon != nullptr && weapon->CanDualWield());
            break;
        }
        case ItemType::ARMOR:
            armorClass = Add("Armor class bonus", MakeNumberField(-30, 100, armor != nullptr ? armor->GetArmorClassBonus() : 1));
            slot = Add("Worn on", MakeChosenBox(ArmorSlot::SHIELD, armor != nullptr ? armor->GetSlot() : ArmorSlot::CHEST));
            category = Add("Category", MakeChosenBox(ArmorCategory::HEAVY,
                           armor != nullptr && armor->GetCategory() != ArmorCategory::SHIELD ? armor->GetCategory()
                                                                                             : ArmorCategory::LIGHT));
            for (int i = 0; i <= static_cast<int>(StatType::CHARISMA); i++)
            {
                const StatType stat = static_cast<StatType>(i);
                needed.push_back(Add(ToQt(ToString(stat)) + " needed",
                                     MakeNumberField(0, 30, armor != nullptr ? armor->GetRequirement(stat) : 0)));
            }
            for (int i = 0; i <= static_cast<int>(DamageTypes::TRUE_DAMAGE); i++)
            {
                const float share = armor != nullptr ? armor->GetResistance(static_cast<DamageTypes>(i)) : 0;
                resistances.push_back(Add("Stops this much " + ToQt(ToString(static_cast<DamageTypes>(i))).toLower() + " damage",
                                          MakeNumberField(0, 100, qRound(share * 100))));
                resistances.back()->setSuffix("%");
            }
            break;
        case ItemType::CONSUMABLE:
            effects = Add("What it does", new EffectsField(consumable));
            uses = Add("Times you can use it", MakeNumberField(1, 1000, consumable != nullptr ? consumable->GetUses() : 1));
            break;
        case ItemType::EQUIPMENT:
            category = Add("Category", MakeChosenBox(EquipmentCategory::OTHER,
                           equipment != nullptr ? equipment->GetCategory() : EquipmentCategory{}));
            slot = Add("Worn on", MakeChosenBox(EquipmentSlot::NONE, equipment != nullptr ? equipment->GetSlot() : EquipmentSlot{}));
            hands = Add("Hands needed", MakeNumberField(0, 2, equipment != nullptr ? equipment->GetRequiredHands() : 0));
            break;
        case ItemType::MATERIAL:
            category = Add("Category", MakeChosenBox(MaterialCategory::OTHER,
                           material != nullptr ? material->GetCategory() : MaterialCategory{}));
            rarity = Add("Rarity", MakeChosenBox(MaterialRarity::LEGENDARY,
                         material != nullptr ? material->GetRarity() : MaterialRarity{}));
            break;
        default:   // quest items and other things only have what every item has
            break;
        }
    }

    void Show(bool visible)
    {
        for (QWidget* field : fields)
            form->setRowVisible(field, visible);
    }

    std::string Name() const
    {
        return ReadName(name);
    }

    // 'item' has to be of the type that these fields were made for
    void Apply(Item& item) const
    {
        item.SetName(Name());
        item.SetIcon(icon->GetIconName());
        item.SetDesc(description->text().toStdString());
        item.SetWeight(static_cast<float>(weight->value()));
        item.SetValue(static_cast<float>(value->value()));
        switch (type)
        {
        case ItemType::WEAPON:
        {
            Weapon& weapon = static_cast<Weapon&>(item);
            weapon.SetDamage(DiceRoll(diceCount->value(), static_cast<DiceTypes>(die->currentData().toInt()), bonus->value()));
            weapon.SetDamageType(PickedEnum<DamageTypes>(damageType));
            weapon.SetCategory(PickedEnum<WeaponCategory>(category));
            weapon.SetRange(range->value());
            weapon.SetHandRequirement(twoHands->isChecked());
            weapon.SetCanDualWield(dualWield->isChecked());
            break;
        }
        case ItemType::ARMOR:
        {
            Armor& armor = static_cast<Armor&>(item);
            armor.SetArmorClassBonus(armorClass->value());
            armor.SetSlot(PickedEnum<ArmorSlot>(slot));
            armor.SetCategory(armor.GetSlot() == ArmorSlot::SHIELD ? ArmorCategory::SHIELD
                                                                   : PickedEnum<ArmorCategory>(category));
            for (std::size_t i = 0; i < needed.size(); i++)
            {
                const StatType stat = static_cast<StatType>(i);
                armor.RemoveRequirement(stat);
                if (needed[i]->value() > 0)
                    armor.SetRequirement(stat, needed[i]->value());
            }
            for (std::size_t i = 0; i < resistances.size(); i++)
            {
                const DamageTypes damage = static_cast<DamageTypes>(i);
                armor.RemoveResistance(damage);
                if (resistances[i]->value() > 0)
                    armor.SetResistance(damage, resistances[i]->value() / 100.0f);
            }
            break;
        }
        case ItemType::CONSUMABLE:
            effects->Fill(static_cast<Consumable&>(item));
            static_cast<Consumable&>(item).SetUses(uses->value());
            break;
        case ItemType::EQUIPMENT:
        {
            Equipment& equipment = static_cast<Equipment&>(item);
            equipment.SetCategory(PickedEnum<EquipmentCategory>(category));
            equipment.SetSlot(PickedEnum<EquipmentSlot>(slot));
            equipment.SetRequiredHands(hands->value());
            break;
        }
        case ItemType::MATERIAL:
            static_cast<Material&>(item).SetCategory(PickedEnum<MaterialCategory>(category));
            static_cast<Material&>(item).SetRarity(PickedEnum<MaterialRarity>(rarity));
            break;
        default:
            break;
        }
    }

private:
    template <typename T>
    T* Add(const QString& label, T* field)
    {
        form->addRow(label, field);
        fields.push_back(field);
        return field;
    }

    QFormLayout* form;
    ItemType type;
    std::vector<QWidget*> fields;
    QLineEdit* name = nullptr;
    IconField* icon = nullptr;
    QLineEdit* description = nullptr;
    QDoubleSpinBox* weight = nullptr;
    QDoubleSpinBox* value = nullptr;
    QSpinBox* diceCount = nullptr;   // the fields below stay null when the category doesn't have them
    QComboBox* die = nullptr;
    QSpinBox* bonus = nullptr;
    QComboBox* damageType = nullptr;
    QComboBox* category = nullptr;
    QSpinBox* range = nullptr;
    QCheckBox* twoHands = nullptr;
    QCheckBox* dualWield = nullptr;
    QSpinBox* armorClass = nullptr;
    QComboBox* slot = nullptr;
    std::vector<QSpinBox*> needed;
    std::vector<QSpinBox*> resistances;
    EffectsField* effects = nullptr;
    QSpinBox* uses = nullptr;
    QSpinBox* hands = nullptr;
    QComboBox* rarity = nullptr;
};

static const std::vector<ItemType> ITEM_CATEGORIES = {ItemType::WEAPON, ItemType::ARMOR, ItemType::CONSUMABLE,
                                                      ItemType::EQUIPMENT, ItemType::MATERIAL};

// The first menu: one big button per category. Returns false if it was cancelled.
static bool PickItemCategory(QWidget* parent, ItemType& picked)
{
    Panel dialog("What kind of item?", parent);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    for (ItemType type : ITEM_CATEGORIES)
    {
        const std::string name = ToString(type);
        QPushButton* button = new QPushButton(StandardIcon(IconNameFor(ToQt(name)).toStdString()), ToQt(name));
        button->setIconSize({40, 40});
        button->setMinimumWidth(260);
        QObject::connect(button, &QPushButton::clicked, &dialog, [&dialog, &picked, type]()
        {
            picked = type;
            dialog.accept();
        });
        layout->addWidget(button);
    }
    QPushButton* cancel = new QPushButton("Cancel");
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    layout->addWidget(cancel);
    return dialog.exec() == QDialog::Accepted;
}

static void CheckItemName(const Campaign& campaign, const std::string& name, const Item* self)
{
    for (const std::unique_ptr<Item>& i : campaign.GetItems())
    {
        if (i.get() != self && i->GetName() == name)
            throw std::invalid_argument("This item is already in the campaign");
    }
}

bool AddItemForm(QWidget* parent, Campaign& campaign)
{
    ItemType type;
    if (!PickItemCategory(parent, type))
        return false;

    QComboBox* item = new QComboBox;
    for (const std::string& name : DefaultItemNames(type))
        item->addItem(StandardIcon(IconNameFor(ToQt(name)).toStdString()), ToQt(name));
    const int ownRow = item->count();
    const QIcon typeIcon = StandardIcon(IconNameFor(ToQt(ToString(type))).toStdString());
    if (campaign.IsCustom())
        item->addItem(typeIcon, "My own");

    QFormLayout* fields = new QFormLayout(new QWidget);
    fields->addRow("Item", item);
    std::unique_ptr<OwnItemFields> own;   // only a custom campaign has items of its own
    if (campaign.IsCustom())
        own = std::make_unique<OwnItemFields>(fields, type, nullptr, typeIcon);
    auto showFields = [&]()
    {
        if (own)
            own->Show(item->currentIndex() == ownRow);
    };
    QObject::connect(item, &QComboBox::currentIndexChanged, fields, showFields);
    showFields();
    QFormLayout* form = campaign.IsCustom() ? Scrolling(fields) : fields;

    return RunForm(parent, "Add " + ToQt(ToString(type)).toLower(), form, [&]()
    {
        const bool isOwn = own && item->currentIndex() == ownRow;
        const std::string itemName = isOwn ? own->Name() : item->currentText().toStdString();
        CheckItemName(campaign, itemName, nullptr);

        const ItemID id = campaign.NextItemID();
        if (!isOwn)
        {
            // The icon is saved with it, so it stays when the name changes
            campaign.AddItem(CreateDefaultItem(itemName, id)).SetIcon(IconNameFor(item->currentText()).toStdString());
            return;
        }
        std::unique_ptr<Item> ownItem;
        switch (type)
        {
        case ItemType::WEAPON: ownItem = std::make_unique<Weapon>(id); break;
        case ItemType::ARMOR: ownItem = std::make_unique<Armor>(id); break;
        case ItemType::CONSUMABLE: ownItem = std::make_unique<Consumable>(id); break;
        case ItemType::EQUIPMENT: ownItem = std::make_unique<Equipment>(id); break;
        default: ownItem = std::make_unique<Material>(id); break;
        }
        own->Apply(*ownItem);
        campaign.AddItem(std::move(ownItem));
    });
}

void ItemDetailsForm(QWidget* parent, Campaign& campaign, Item& item)
{
    const QString title = "Details of " + ToQt(item.GetName());
    QFormLayout* fields = new QFormLayout(new QWidget);

    if (campaign.IsCustom())
    {
        // Everything about the item can be changed
        OwnItemFields own(fields, item.GetType(), &item, IconFor(item));
        RunForm(parent, title, Scrolling(fields), [&]()
        {
            CheckItemName(campaign, own.Name(), &item);
            const std::string oldName = item.GetName();
            own.Apply(item);

            // What characters carry are copies with their own ID, found by the old name
            for (const std::unique_ptr<Character>& character : campaign.GetCharacters())
            {
                std::vector<ItemID> copies;
                for (const auto& [id, copy] : character->GetInventory().GetItems())
                {
                    if (copy.get() != &item && copy->GetName() == oldName && copy->GetType() == item.GetType())
                        copies.push_back(id);
                }
                for (const ItemID id : copies)
                {
                    const bool wasEquipped = character->GetLoadout().IsEquipped(id);
                    std::unique_ptr<Item> copy = character->TakeItem(id);   // also takes it off
                    own.Apply(*copy);
                    character->AddItem(std::move(copy));
                    if (wasEquipped)
                        character->Equip(id);   // stays off if they can't use it any more
                }
            }
        }, "Save details");
        return;
    }

    // A standard campaign only changes how it is called and looks
    QLineEdit* name = new QLineEdit(ToQt(item.GetName()));
    IconField* icon = new IconField(item.GetIcon(), IconFor(item));
    QLineEdit* description = new QLineEdit(ToQt(item.GetDesc()));
    fields->addRow("Name", name);
    fields->addRow("Icon", icon);
    fields->addRow("Description", description);

    RunForm(parent, title, fields, [&]()
    {
        const std::string text = ReadName(name);
        CheckItemName(campaign, text, &item);
        item.SetName(text);
        item.SetIcon(icon->GetIconName());
        item.SetDesc(description->text().toStdString());
    }, "Save details");
}

// ---- Quest ----

// Add and Details use the same form. 'quest' is null when a new one is made.
static bool QuestForm(QWidget* parent, Campaign& campaign, Quest* quest)
{
    QLineEdit* title = new QLineEdit;
    QPlainTextEdit* description = new QPlainTextEdit;

    // Everyone who can be the target: the groups, the enemies, and the NPCs that want to fight
    const std::vector<std::unique_ptr<EnemyGroup>>& groups = campaign.GetGroups();
    const std::vector<Item*> items = GetSortedItems(campaign);
    std::vector<POI*> places = GetSortedPlaces(campaign);
    places.erase(std::remove_if(places.begin(), places.end(),
                                [](const POI* p) { return p->GetKind() == POIKind::ENEMIES; }),
                 places.end());
    std::vector<Character*> targets = GetCharacters(campaign, true);
    const std::vector<const Character*> current = quest != nullptr ? quest->GetTargets() : std::vector<const Character*>();
    for (Character* c : GetCharacters(campaign, false))
    {
        if (static_cast<NPC*>(c)->GetAttitude() == CharacterAttitude::HOSTILE
            || std::find(current.begin(), current.end(), c) != current.end())
            targets.push_back(c);
    }

    QComboBox* goal = MakeEnumBox(QuestGoal::SEARCH_PLACE);
    QComboBox* target = new QComboBox;
    for (const std::unique_ptr<EnemyGroup>& g : groups)
        target->addItem(StandardIcon("enemy"), "Group: " + ToQt(g->GetName()));
    for (const Character* c : targets)
        target->addItem(IconFor(*c), ToQt(c->GetInfo().name));
    QComboBox* item = new QComboBox;
    for (const Item* i : items)
        item->addItem(IconFor(*i), ToQt(i->GetName()));
    QComboBox* place = new QComboBox;
    for (const POI* p : places)
        place->addItem(IconFor(*p), ToQt(p->GetName()));
    QCheckBox* mustReturn = new QCheckBox("Return to who gave the quest");
    QPlainTextEdit* ending = new QPlainTextEdit;
    ending->setPlaceholderText("What the players read when they completed it, may be empty");
    description->setMaximumHeight(100);
    ending->setMaximumHeight(70);

    // The quests that have to be completed first
    std::vector<Quest*> others;
    QListWidget* after = new QListWidget;
    after->setMaximumHeight(100);
    for (const std::unique_ptr<Quest>& q : campaign.GetQuests())
    {
        if (q.get() == quest)
            continue;
        others.push_back(q.get());
        QListWidgetItem* row = new QListWidgetItem(ToQt(q->GetTitle()), after);
        const bool isFirst = quest != nullptr && std::find(quest->GetAfter().begin(), quest->GetAfter().end(), q.get()) != quest->GetAfter().end();
        row->setCheckState(isFirst ? Qt::Checked : Qt::Unchecked);
    }
    QCheckBox* startsByItself = new QCheckBox("Starts by itself, nobody has to give it");

    if (quest != nullptr)
    {
        title->setText(ToQt(quest->GetTitle()));
        description->setPlainText(ToQt(quest->GetDescription()));
        goal->setCurrentIndex(static_cast<int>(quest->GetGoal()));
        mustReturn->setChecked(quest->MustReturn());
        startsByItself->setChecked(quest->StartsByItself());
        ending->setPlainText(ToQt(quest->GetEnding()));
        for (std::size_t i = 0; i < groups.size(); i++)
        {
            if (groups[i].get() == quest->GetTargetGroup())
                target->setCurrentIndex(static_cast<int>(i));
        }
        for (std::size_t i = 0; i < targets.size(); i++)
        {
            if (!current.empty() && targets[i] == current.front())
                target->setCurrentIndex(static_cast<int>(groups.size() + i));
        }
        for (std::size_t i = 0; i < items.size(); i++)
        {
            if (items[i]->GetID() == quest->GetItem())
                item->setCurrentIndex(static_cast<int>(i));
        }
        for (std::size_t i = 0; i < places.size(); i++)
        {
            if (places[i] == quest->GetPlace())
                place->setCurrentIndex(static_cast<int>(i));
        }
    }

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Title", title);
    form->addRow("Description", description);
    form->addRow("Goal", goal);
    form->addRow("Who to defeat", target);
    form->addRow("Item to obtain", item);
    form->addRow("Place to search", place);
    form->addRow("", mustReturn);
    form->addRow("Text at the end", ending);
    form->addRow("Only after", after);
    form->addRow("", startsByItself);
    form->setRowVisible(after, !others.empty());

    auto showGoal = [&]()
    {
        const QuestGoal picked = PickedEnum<QuestGoal>(goal);
        form->setRowVisible(target, picked == QuestGoal::DEFEAT);
        form->setRowVisible(item, picked == QuestGoal::OBTAIN_ITEM);
        form->setRowVisible(place, picked == QuestGoal::SEARCH_PLACE);
        form->setRowVisible(mustReturn, picked != QuestGoal::PLAYERS_DECIDE);
    };
    QObject::connect(goal, &QComboBox::currentIndexChanged, form, showGoal);
    showGoal();

    return RunForm(parent, quest == nullptr ? "Add quest" : "Details of the quest", form, [&]()
    {
        const std::string text = ReadName(title);
        std::vector<const Quest*> first;
        for (std::size_t i = 0; i < others.size(); i++)
        {
            if (after->item(static_cast<int>(i))->checkState() == Qt::Checked)
                first.push_back(others[i]);
        }
        if (quest != nullptr)   // before anything changes, because this can refuse it
            quest->SetAfter(first);
        const QuestGoal picked = PickedEnum<QuestGoal>(goal);
        if (picked == QuestGoal::DEFEAT && target->count() == 0)
            throw std::invalid_argument("There is nobody to defeat yet. Make an enemy or a group first.");
        if (picked == QuestGoal::OBTAIN_ITEM && items.empty())
            throw std::invalid_argument("There are no items yet. Make one first.");
        if (picked == QuestGoal::SEARCH_PLACE && places.empty())
            throw std::invalid_argument("There are no places yet. Make one first.");

        Quest& q = quest != nullptr ? *quest : campaign.AddQuest(std::make_unique<Quest>(text));
        q.SetTitle(text);
        q.SetAfter(first);
        q.SetDescription(description->toPlainText().toStdString());
        q.SetMustReturn(picked != QuestGoal::PLAYERS_DECIDE && mustReturn->isChecked());
        q.SetStartsByItself(startsByItself->isChecked());
        q.SetEnding(ending->toPlainText().trimmed().toStdString());
        switch (picked)
        {
        case QuestGoal::PLAYERS_DECIDE:
            q.ClearGoal();
            break;
        case QuestGoal::DEFEAT:
        {
            const int row = target->currentIndex();
            const int groupCount = static_cast<int>(groups.size());
            if (row < groupCount)
                q.SetTargetGroup(groups[row].get());
            else
                q.SetTargets({targets[row - groupCount]});
            break;
        }
        case QuestGoal::OBTAIN_ITEM:
            q.SetItem(items[item->currentIndex()]->GetID());
            break;
        case QuestGoal::SEARCH_PLACE:
            q.SetPlace(places[place->currentIndex()]);
            break;
        }
    });
}

bool AddQuestForm(QWidget* parent, Campaign& campaign)
{
    return QuestForm(parent, campaign, nullptr);
}

void QuestDetailsForm(QWidget* parent, Campaign& campaign, Quest& quest)
{
    QuestForm(parent, campaign, &quest);
}

// ---- Travel events ----

// number = the event that is changed, -1 = a new one
static bool TravelEventForm(QWidget* parent, Campaign& campaign, int number)
{
    std::vector<TravelEvent> events = campaign.GetTravelEvents();
    const TravelEvent event = number >= 0 ? events[number]
        : TravelEvent{"", "", Skill::SURVIVAL, 12, "", TravelResult::INSPIRATION, "", TravelResult::HURT};

    QLineEdit* title = new QLineEdit(ToQt(event.title));
    title->setPlaceholderText("Such as: A broken bridge");
    auto textBox = [](const std::string& text, const QString& placeholder)
    {
        QPlainTextEdit* box = new QPlainTextEdit(ToQt(text));
        box->setPlaceholderText(placeholder);
        box->setFixedHeight(60);
        return box;
    };
    QPlainTextEdit* story = textBox(event.story, "Read to the players before they roll");
    QPlainTextEdit* successText = textBox(event.successText, "What happens when the roll succeeds");
    QPlainTextEdit* failureText = textBox(event.failureText, "What happens when the roll fails");
    QComboBox* land = MakeEnumBox(BiomeKind::VOLCANIC);
    land->insertItem(0, "Everywhere");
    land->setCurrentIndex(event.land ? static_cast<int>(*event.land) + 1 : 0);
    QComboBox* skill = MakeEnumBox(Skill::INTIMIDATION);
    skill->setCurrentIndex(static_cast<int>(event.skill));
    QSpinBox* needed = MakeNumberField(1, 30, event.needed);
    QComboBox* success = MakeEnumBox(TravelResult::INSPIRATION);
    success->setCurrentIndex(static_cast<int>(event.success));
    QComboBox* failure = MakeEnumBox(TravelResult::INSPIRATION);
    failure->setCurrentIndex(static_cast<int>(event.failure));

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Title", title);
    form->addRow("Where", land);
    form->addRow("What happens", story);
    form->addRow("Skill check", skill);
    form->addRow("Number to reach", needed);
    form->addRow("When it works", successText);
    form->addRow("Then", success);
    form->addRow("When it fails", failureText);
    form->addRow("Then", failure);

    return RunForm(parent, "Something on the road", form, [&]()
    {
        TravelEvent filled{title->text().trimmed().toStdString(), story->toPlainText().trimmed().toStdString(),
                           PickedEnum<Skill>(skill), needed->value(),
                           successText->toPlainText().trimmed().toStdString(), PickedEnum<TravelResult>(success),
                           failureText->toPlainText().trimmed().toStdString(), PickedEnum<TravelResult>(failure)};
        if (land->currentIndex() > 0)
            filled.land = static_cast<BiomeKind>(land->currentIndex() - 1);
        if (number >= 0)
            events[number] = filled;
        else
            events.push_back(filled);
        campaign.SetTravelEvents(events);
    });
}

bool AddTravelEventForm(QWidget* parent, Campaign& campaign)
{
    return TravelEventForm(parent, campaign, -1);
}

void TravelEventDetailsForm(QWidget* parent, Campaign& campaign, int number)
{
    TravelEventForm(parent, campaign, number);
}

// ---- Crafting recipes ----

// number = the recipe that is changed, -1 = a new one
static bool RecipeForm(QWidget* parent, Campaign& campaign, int number)
{
    std::vector<Recipe> recipes = campaign.GetRecipes();
    const Recipe recipe = number >= 0 ? recipes[number] : Recipe{0, {}};

    QComboBox* result = new QComboBox;
    auto fillResults = [&campaign, result](ItemID chosen)
    {
        result->clear();
        for (const Item* item : GetSortedItems(campaign))
        {
            result->addItem(IconFor(*item), ToQt(item->GetName()), item->GetID());
            if (item->GetID() == chosen)
                result->setCurrentIndex(result->count() - 1);
        }
    };
    fillResults(recipe.result);
    QPushButton* newResult = new QPushButton("New item");
    newResult->setAutoDefault(false);
    QObject::connect(newResult, &QPushButton::clicked, result, [&campaign, newResult, fillResults]()
    {
        if (AddItemForm(newResult, campaign))
            fillResults(campaign.GetItems().back()->GetID());
    });
    QWidget* resultRow = new QWidget;
    QHBoxLayout* resultLayout = new QHBoxLayout(resultRow);
    resultLayout->setContentsMargins(0, 0, 0, 0);
    resultLayout->addWidget(result, 1);
    resultLayout->addWidget(newResult);

    std::vector<std::pair<ItemID, int>> current;
    for (const Ingredient& i : recipe.ingredients)
        current.push_back({i.item, i.amount});
    ItemNumberField* materials = new ItemNumberField(campaign, current, 1, 99, " x", [](const Item&) { return 1; });

    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow("Makes", resultRow);
    form->addRow("Needs", materials);

    return RunForm(parent, "Crafting recipe", form, [&]()
    {
        Recipe filled{result->currentData().toInt(), {}};
        for (const auto& [id, amount] : materials->Get())
            filled.ingredients.push_back({id, amount});
        if (number >= 0)
            recipes[number] = filled;
        else
            recipes.push_back(filled);
        campaign.SetRecipes(recipes);
    });
}

bool AddRecipeForm(QWidget* parent, Campaign& campaign)
{
    return RecipeForm(parent, campaign, -1);
}

void RecipeDetailsForm(QWidget* parent, Campaign& campaign, int number)
{
    RecipeForm(parent, campaign, number);
}

// ---- Rules ----

bool RulesForm(QWidget* parent, Campaign& campaign)
{
    const auto* current = dynamic_cast<const CustomRuleset*>(&campaign.GetRuleset());
    const CustomRules old = current != nullptr ? current->GetRules() : CustomRules();

    // Many fields, so they scroll
    QWidget* page = new QWidget;
    QFormLayout* fields = new QFormLayout(page);
    fields->setRowWrapPolicy(QFormLayout::WrapAllRows);   // label above its field, so it stays narrow
    auto add = [&](const QString& label, auto* field)
    {
        fields->addRow(label, field);
        return field;
    };
    auto statBox = [&](const QString& label, StatType chosen)
    {
        QComboBox* box = add(label, MakeEnumBox(StatType::CHARISMA));
        box->setCurrentIndex(static_cast<int>(chosen));
        return box;
    };

    QLineEdit* name = add("Name of the rules", new QLineEdit(ToQt(old.name)));
    QSpinBox* maxStat = add("Highest stat for players", MakeNumberField(20, 30, old.maxStat));
    QSpinBox* average = add("Stat that gives +0", MakeNumberField(1, 20, old.averageStat));
    QSpinBox* step = add("Stat points for each +1", MakeNumberField(1, 10, old.pointsPerModifier));
    QStringList xp;
    for (const int value : old.levelXp)
        xp.append(QString::number(value));
    QPlainTextEdit* levels = add("XP for each level", new QPlainTextEdit(xp.join(", ")));
    levels->setFixedHeight(90);
    levels->setTabChangesFocus(true);
    QSpinBox* proficiency = add("Proficiency bonus at level 1", MakeNumberField(0, 20, old.proficiency));
    QSpinBox* every = add("+1 bonus every so many levels", MakeNumberField(1, 100, old.proficiencyEvery));
    QSpinBox* armor = add("Armor class without armor", MakeNumberField(0, 30, old.baseArmorClass));
    QComboBox* melee = statBox("Melee attacks use", old.meleeStat);
    QComboBox* ranged = statBox("Ranged attacks use", old.rangedStat);
    QComboBox* magic = statBox("Magic attacks use", old.magicStat);
    QSpinBox* critical = add("Critical hit from a roll of", MakeNumberField(2, 21, old.criticalFrom));
    QSpinBox* miss = add("Always a miss up to", MakeNumberField(0, 19, old.missUpTo));
    QComboBox* initiative = add("Initiative die", new QComboBox);
    for (const int sides : {4, 6, 8, 10, 12, 20, 100})
    {
        initiative->addItem("d" + QString::number(sides), sides);
        if (sides == static_cast<int>(old.initiativeDie))
            initiative->setCurrentIndex(initiative->count() - 1);
    }
    QSpinBox* enemyXp = add("XP for enemies (% of 5e)", MakeNumberField(0, 1000, old.enemyXpPercent));

    std::vector<QSpinBox*> hitDice;
    for (int i = 0; i < static_cast<int>(CharacterClass::UNSET); i++)
    {
        const CharacterClass characterClass = static_cast<CharacterClass>(i);
        const auto found = old.hitDie.find(characterClass);
        hitDice.push_back(add("Hit die of the " + ToQt(ToString(characterClass)).toLower(),
                              MakeNumberField(1, 100, found != old.hitDie.end() ? found->second : DefaultHitDie(characterClass))));
    }

    QScrollArea* scroll = new QScrollArea;
    scroll->setWidget(page);
    scroll->setWidgetResizable(true);
    scroll->setMinimumSize(440, 440);
    QFormLayout* form = new QFormLayout(new QWidget);
    form->addRow(scroll);

    return RunForm(parent, "Rules of the game", form, [&]()
    {
        CustomRules rules = old;   // keeps the own abilities
        rules.name = ReadName(name);
        rules.maxStat = maxStat->value();
        rules.averageStat = average->value();
        rules.pointsPerModifier = step->value();
        rules.levelXp.clear();
        for (const QString& part : levels->toPlainText().split(',', Qt::SkipEmptyParts))
        {
            bool isNumber = false;
            rules.levelXp.push_back(part.trimmed().toInt(&isNumber));
            if (!isNumber)
                throw std::invalid_argument("The XP for the levels are numbers with a comma between them");
        }
        rules.proficiency = proficiency->value();
        rules.proficiencyEvery = every->value();
        rules.baseArmorClass = armor->value();
        rules.meleeStat = PickedEnum<StatType>(melee);
        rules.rangedStat = PickedEnum<StatType>(ranged);
        rules.magicStat = PickedEnum<StatType>(magic);
        rules.criticalFrom = critical->value();
        rules.missUpTo = miss->value();
        rules.initiativeDie = static_cast<DiceTypes>(initiative->currentData().toInt());
        rules.enemyXpPercent = enemyXp->value();
        for (std::size_t i = 0; i < hitDice.size(); i++)
            rules.hitDie[static_cast<CharacterClass>(i)] = hitDice[i]->value();
        campaign.SetRuleset(std::make_unique<CustomRuleset>(rules));
    });
}

// One own ability. Returns false if it was cancelled.
static bool AbilityForm(QWidget* parent, CharacterClass& characterClass, Ability& ability)
{
    QFormLayout* fields = new QFormLayout(new QWidget);
    auto add = [&](const QString& label, auto* field)
    {
        fields->addRow(label, field);
        return field;
    };
    QComboBox* owner = add("Class", MakeChosenBox(CharacterClass::WIZARD, characterClass));
    QLineEdit* name = add("Name", new QLineEdit(ToQt(ability.name)));
    name->setPlaceholderText("The name of a standard ability replaces it");
    QLineEdit* description = add("Description", new QLineEdit(ToQt(ability.description)));
    QSpinBox* level = add("From level", MakeNumberField(1, 100, ability.level));
    QSpinBox* uses = add("Times until rest (0 = no limit)", MakeNumberField(0, 100, ability.uses));
    QCheckBox* bonusAction = add("Bonus action", new QCheckBox);
    bonusAction->setChecked(ability.isBonus);
    QComboBox* kind = add("How it works", MakeChosenBox(AbilityKind::EXTRA_ACTION, ability.kind));
    QComboBox* target = add("Who it is for", MakeChosenBox(AbilityTarget::SELF, ability.target));
    QSpinBox* diceCount = add("Number of dice", MakeNumberField(1, 100, ability.dice.GetCount()));
    QComboBox* die = add("Dice", MakeDieBox(ability.dice.GetDie()));
    QSpinBox* bonus = add("Bonus on the dice", MakeNumberField(-100, 1000, ability.dice.GetBonus()));
    QComboBox* damage = add("Damage type", MakeChosenBox(DamageTypes::TRUE_DAMAGE, ability.damageType));
    QComboBox* stat = add("Stat of the user", MakeChosenBox(StatType::CHARISMA, ability.stat));
    QComboBox* saveStat = add("Stat to resist it", MakeChosenBox(StatType::CHARISMA, ability.saveStat));
    QComboBox* condition = add("Condition it gives", MakeChosenBox(Condition::RECKLESS, ability.condition));
    condition->setItemText(0, "None");
    QSpinBox* hits = add("Number of hits", MakeNumberField(1, 20, ability.hits));

    return RunForm(parent, "Class ability", Scrolling(fields), [&]()
    {
        Ability made;
        made.name = ReadName(name);
        made.description = description->text().toStdString();
        made.level = level->value();
        made.uses = uses->value();
        made.isBonus = bonusAction->isChecked();
        made.kind = PickedEnum<AbilityKind>(kind);
        made.target = PickedEnum<AbilityTarget>(target);
        made.dice = DiceRoll(diceCount->value(), static_cast<DiceTypes>(die->currentData().toInt()), bonus->value());
        made.damageType = PickedEnum<DamageTypes>(damage);
        made.stat = PickedEnum<StatType>(stat);
        made.saveStat = PickedEnum<StatType>(saveStat);
        made.condition = PickedEnum<Condition>(condition);
        made.hits = hits->value();
        ability = made;
        characterClass = PickedEnum<CharacterClass>(owner);
    });
}

bool AbilitiesForm(QWidget* parent, Campaign& campaign)
{
    const auto* current = dynamic_cast<const CustomRuleset*>(&campaign.GetRuleset());
    CustomRules rules = current != nullptr ? current->GetRules() : CustomRules();

    std::vector<std::pair<CharacterClass, Ability>> own;
    for (const auto& [characterClass, abilities] : rules.abilities)
    {
        for (const Ability& a : abilities)
            own.push_back({characterClass, a});
    }

    QListWidget* list = new QListWidget;
    auto refresh = [&]()
    {
        list->clear();
        for (const auto& [characterClass, a] : own)
            list->addItem(ToQt(ToString(characterClass)) + ": " + ToQt(a.name) + " (level " + QString::number(a.level) + ")");
    };
    refresh();

    QWidget* buttons = new QWidget;
    QHBoxLayout* line = new QHBoxLayout(buttons);
    line->setContentsMargins(0, 0, 0, 0);
    auto addButton = [&](const QString& text, std::function<void()> action)
    {
        QPushButton* button = new QPushButton(text);
        button->setAutoDefault(false);
        QObject::connect(button, &QPushButton::clicked, button, [action, &refresh]()
        {
            action();
            refresh();
        });
        line->addWidget(button);
    };
    addButton("New ability", [&]()
    {
        CharacterClass characterClass = CharacterClass{};
        Ability ability;
        if (AbilityForm(list, characterClass, ability))
            own.push_back({characterClass, ability});
    });
    addButton("Change", [&]()
    {
        const int row = list->currentRow();
        if (row >= 0)
            AbilityForm(list, own[row].first, own[row].second);
    });
    addButton("Remove", [&]()
    {
        if (list->currentRow() >= 0)
            own.erase(own.begin() + list->currentRow());
    });

    QListWidget* standard = new QListWidget;
    std::vector<std::pair<CharacterClass, std::string>> standardRows;
    for (int i = 0; i < static_cast<int>(CharacterClass::UNSET); i++)
    {
        const CharacterClass characterClass = static_cast<CharacterClass>(i);
        const auto removed = rules.removedAbilities.find(characterClass);
        for (const Ability& a : ClassAbilities(characterClass, 100))
        {
            QListWidgetItem* row = new QListWidgetItem(ToQt(ToString(characterClass)) + ": " + ToQt(a.name), standard);
            const bool isGone = removed != rules.removedAbilities.end() && removed->second.count(a.name) > 0;
            row->setCheckState(isGone ? Qt::Unchecked : Qt::Checked);
            standardRows.push_back({characterClass, a.name});
        }
    }

    QFormLayout* form = new QFormLayout(new QWidget);
    form->setRowWrapPolicy(QFormLayout::WrapAllRows);
    form->addRow("Your own", list);
    form->addRow(buttons);
    form->addRow("Standard ones (untick to take away)", standard);

    return RunForm(parent, "Class abilities", form, [&]()
    {
        rules.abilities.clear();
        for (const auto& [characterClass, ability] : own)
            rules.abilities[characterClass].push_back(ability);
        rules.removedAbilities.clear();
        for (std::size_t i = 0; i < standardRows.size(); i++)
        {
            if (standard->item(static_cast<int>(i))->checkState() == Qt::Unchecked)
                rules.removedAbilities[standardRows[i].first].insert(standardRows[i].second);
        }
        campaign.SetRuleset(std::make_unique<CustomRuleset>(rules));
    });
}

} // namespace cforge
