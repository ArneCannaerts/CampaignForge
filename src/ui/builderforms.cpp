#include "ui/builderforms.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <functional>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "content/defaultoptions.h"
#include "ui/uihelpers.h"
#include "world/castle.h"
#include "world/caves.h"
#include "world/city.h"
#include "world/coast.h"
#include "world/desert.h"
#include "world/dungeon.h"
#include "world/forest.h"
#include "world/jungle.h"
#include "world/mountain.h"
#include "world/plains.h"
#include "world/snow.h"
#include "world/swamp.h"
#include "world/volcanic.h"

// ---- Parts that every form uses ----

// Shows a form with OK and Cancel. OK calls 'add'; if that throws, the message is shown and the
// form stays open so the mistake can be fixed.
static bool RunForm(QWidget* parent, const QString& title, QFormLayout* fields, std::function<void()> add)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(420);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addLayout(fields);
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

// A list where every row can be ticked
static QListWidget* MakeTickList(const QStringList& rows)
{
    QListWidget* list = new QListWidget;
    list->setMaximumHeight(110);
    for (const QString& text : rows)
    {
        QListWidgetItem* item = new QListWidgetItem(text, list);
        item->setCheckState(Qt::Unchecked);
    }
    return list;
}

static bool IsTicked(const QListWidget* list, int row)
{
    return list->item(row)->checkState() == Qt::Checked;
}

// The list of drops in a form: every campaign item with a tick box and a chance in percent
class DropsField : public QScrollArea   // scrolls, so a long list of items still fits on the screen
{
public:
    explicit DropsField(const Campaign& campaign)
    {
        QWidget* content = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(content);

        for (const std::unique_ptr<Item>& item : campaign.GetItems())
        {
            Row row;
            row.id = item->GetID();
            row.drops = new QCheckBox(ToQt(item->GetName()));
            row.chance = MakeNumberField(1, 100, 50);
            row.chance->setSuffix(" %");
            row.chance->setEnabled(false);   // only useful when the item is ticked
            QObject::connect(row.drops, &QCheckBox::toggled, row.chance, &QWidget::setEnabled);

            QHBoxLayout* line = new QHBoxLayout;
            line->addWidget(row.drops, 1);
            line->addWidget(row.chance);
            layout->addLayout(line);
            rows.push_back(row);
        }
        if (rows.empty())
            layout->addWidget(new QLabel("Add items to the campaign first."));

        setWidget(content);
        setWidgetResizable(true);
        setMaximumHeight(180);
    }

    // Works for an Enemy and for a POI, both have AddDrop
    template <typename T>
    void AddTo(T& target) const
    {
        for (const Row& row : rows)
        {
            if (row.drops->isChecked())
                target.AddDrop(row.id, row.chance->value());
        }
    }

private:
    struct Row
    {
        ItemID id;
        QCheckBox* drops;
        QSpinBox* chance;
    };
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

bool AddBiomeForm(QWidget* parent, Campaign& campaign)
{
    QComboBox* kind = MakeEnumBox(BiomeKind::VOLCANIC);
    QLineEdit* name = new QLineEdit;
    QSpinBox* left = MakeNumberField(-10000, 10000, 0);
    QSpinBox* top = MakeNumberField(-10000, 10000, 100);
    QSpinBox* width = MakeNumberField(1, 10000, 100);
    QSpinBox* height = MakeNumberField(1, 10000, 100);

    QFormLayout* form = new QFormLayout;
    form->addRow("Kind", kind);
    form->addRow("Name", name);
    form->addRow("Left (x)", left);
    form->addRow("Top (y)", top);
    form->addRow("Width", width);
    form->addRow("Height", height);

    return RunForm(parent, "Add biome", form, [&]()
    {
        // y goes up, so the bottom is lower than the top
        const Area area({left->value(), top->value()},
                        {left->value() + width->value(), top->value() - height->value()});
        campaign.GetMap().AddBiome(MakeBiome(PickedEnum<BiomeKind>(kind), ReadName(name), area));
    });
}

// ---- Point of interest ----

bool AddPoiForm(QWidget* parent, Campaign& campaign)
{
    const std::vector<std::unique_ptr<Biome>>& biomes = campaign.GetMap().GetBiomes();

    // The characters that can live in a place, split in two lists for the form
    std::vector<NPC*> npcs;
    std::vector<Enemy*> enemies;
    QStringList npcNames;
    QStringList enemyNames;
    for (const std::unique_ptr<Character>& c : campaign.GetCharacters())
    {
        if (c->IsEnemy())
        {
            enemies.push_back(static_cast<Enemy*>(c.get()));
            enemyNames.append(ToQt(c->GetInfo().name));
        }
        else if (!c->EarnsXp())   // not a player character, so an NPC
        {
            npcs.push_back(static_cast<NPC*>(c.get()));
            npcNames.append(ToQt(c->GetInfo().name));
        }
    }

    QComboBox* kind = MakeEnumBox(POIKind::DUNGEON);
    QLineEdit* name = new QLineEdit;
    QComboBox* biome = new QComboBox;
    biome->addItem("None");
    for (const std::unique_ptr<Biome>& b : biomes)
        biome->addItem(ToQt(b->GetName()));
    QSpinBox* x = MakeNumberField(-20000, 20000, 0);
    QSpinBox* y = MakeNumberField(-20000, 20000, 0);

    QSpinBox* population = MakeNumberField(0, 10000000, 1000);
    QListWidget* residents = MakeTickList(npcNames);
    QSpinBox* guards = MakeNumberField(0, 100000, 20);
    QComboBox* ruler = new QComboBox;
    ruler->addItem("None");
    ruler->addItems(npcNames);
    QSpinBox* difficulty = MakeNumberField(1, 30, 1);
    QListWidget* dungeonEnemies = MakeTickList(enemyNames);
    DropsField* drops = new DropsField(campaign);

    QFormLayout* form = new QFormLayout;
    form->addRow("Kind", kind);
    form->addRow("Name", name);
    form->addRow("Biome", biome);
    form->addRow("Position x", x);
    form->addRow("Position y", y);
    form->addRow("Population", population);
    form->addRow("Residents", residents);
    form->addRow("Guards", guards);
    form->addRow("Ruler", ruler);
    form->addRow("Difficulty", difficulty);
    form->addRow("Enemies", dungeonEnemies);
    form->addRow("Drops", drops);

    // Only show the fields of the chosen kind
    auto showFields = [=]()
    {
        const POIKind k = PickedEnum<POIKind>(kind);
        form->setRowVisible(population, k == POIKind::CITY);
        form->setRowVisible(residents, k == POIKind::CITY);
        form->setRowVisible(guards, k == POIKind::CASTLE);
        form->setRowVisible(ruler, k == POIKind::CASTLE);
        form->setRowVisible(difficulty, k == POIKind::DUNGEON);
        form->setRowVisible(dungeonEnemies, k == POIKind::DUNGEON);
    };
    QObject::connect(kind, &QComboBox::currentIndexChanged, form, showFields);
    showFields();

    // Picking a biome puts the position in its corner, so it starts out valid
    QObject::connect(biome, &QComboBox::currentIndexChanged, form, [&biomes, x, y](int row)
    {
        if (row < 1)
            return;
        const Coordinate corner = biomes[row - 1]->GetArea().GetTopLeft();
        x->setValue(corner.x);
        y->setValue(corner.y);
    });

    return RunForm(parent, "Add point of interest", form, [&]()
    {
        const std::string poiName = ReadName(name);
        const Coordinate position{x->value(), y->value()};

        const Biome* inBiome = nullptr;
        if (biome->currentIndex() > 0)
            inBiome = biomes[biome->currentIndex() - 1].get();
        if (inBiome != nullptr && !inBiome->GetArea().Contains(position))
            throw std::invalid_argument("This position lies outside " + inBiome->GetName());

        std::unique_ptr<POI> poi;
        switch (PickedEnum<POIKind>(kind))
        {
        case POIKind::CITY:
        {
            auto city = std::make_unique<City>(poiName, position, inBiome, population->value());
            for (int i = 0; i < residents->count(); i++)
            {
                if (IsTicked(residents, i))
                    city->AddResident(*npcs[i]);
            }
            poi = std::move(city);
            break;
        }
        case POIKind::CASTLE:
        {
            auto castle = std::make_unique<Castle>(poiName, position, inBiome, guards->value());
            if (ruler->currentIndex() > 0)
                castle->SetRuler(*npcs[ruler->currentIndex() - 1]);
            poi = std::move(castle);
            break;
        }
        case POIKind::DUNGEON:
        {
            auto dungeon = std::make_unique<Dungeon>(poiName, position, inBiome, difficulty->value());
            for (int i = 0; i < dungeonEnemies->count(); i++)
            {
                if (IsTicked(dungeonEnemies, i))
                    dungeon->AddEnemy(*enemies[i]);
            }
            poi = std::move(dungeon);
            break;
        }
        }
        drops->AddTo(*poi);
        campaign.GetMap().AddPoi(std::move(poi));
    });
}

// ---- NPC ----

bool AddNpcForm(QWidget* parent, Campaign& campaign)
{
    QStringList questTitles;
    for (const std::unique_ptr<Quest>& q : campaign.GetQuests())
        questTitles.append(ToQt(q->GetTitle()));

    QLineEdit* name = new QLineEdit;
    QSpinBox* age = MakeNumberField(0, 1000, 30);
    QComboBox* race = MakeEnumBox(CharacterRace::TIEFLING);
    QComboBox* characterClass = MakeEnumBox(CharacterClass::WIZARD);
    QComboBox* role = new QComboBox;
    for (const std::string& r : DefaultNpcRoles())
        role->addItem(ToQt(r));
    QComboBox* attitude = MakeEnumBox(CharacterAttitude::HOSTILE);
    QListWidget* quests = MakeTickList(questTitles);

    QFormLayout* form = new QFormLayout;
    form->addRow("Name", name);
    form->addRow("Age", age);
    form->addRow("Race", race);
    form->addRow("Class", characterClass);
    form->addRow("Role", role);
    form->addRow("Attitude", attitude);
    form->addRow("Gives quests", quests);

    return RunForm(parent, "Add NPC", form, [&]()
    {
        const std::string npcName = ReadName(name);   // checked before the NPC is made

        NPC& npc = campaign.CreateNPC(PickedEnum<CharacterRace>(race), PickedEnum<CharacterClass>(characterClass));
        npc.SetName(npcName);
        npc.SetAge(age->value());
        npc.SetRole(role->currentText().toStdString());
        npc.SetAttitude(PickedEnum<CharacterAttitude>(attitude));
        for (int i = 0; i < quests->count(); i++)
        {
            if (IsTicked(quests, i))
            {
                npc.SetQuestGiver(true);
                npc.AddQuest(*campaign.GetQuests()[i]);
            }
        }
    });
}

// ---- Enemy ----

bool AddEnemyForm(QWidget* parent, Campaign& campaign)
{
    const std::vector<DefaultEnemy>& options = DefaultEnemies();

    QComboBox* kind = new QComboBox;
    for (const DefaultEnemy& e : options)
        kind->addItem(ToQt(e.name) + " (challenge " + QString::number(e.challengeRating) + ")");
    QLineEdit* name = new QLineEdit(ToQt(options[0].name));
    DropsField* drops = new DropsField(campaign);

    QFormLayout* form = new QFormLayout;
    form->addRow("Enemy", kind);
    form->addRow("Name", name);
    form->addRow("Drops", drops);

    QObject::connect(kind, &QComboBox::currentIndexChanged, form,
                     [&options, name](int row) { name->setText(ToQt(options[row].name)); });

    return RunForm(parent, "Add enemy", form, [&]()
    {
        const std::string enemyName = ReadName(name);
        const DefaultEnemy& option = options[kind->currentIndex()];

        Enemy& enemy = campaign.CreateEnemy(option.race, option.characterClass);
        enemy.SetName(enemyName);
        enemy.SetChallangeRating(option.challengeRating);
        enemy.SetMaxHealth(option.health);
        enemy.SetHealth(option.health);
        drops->AddTo(enemy);
    });
}

// ---- Item ----

bool AddItemForm(QWidget* parent, Campaign& campaign)
{
    QComboBox* item = new QComboBox;
    for (const std::string& name : DefaultItemNames())
        item->addItem(ToQt(name));

    QFormLayout* form = new QFormLayout;
    form->addRow("Item", item);

    return RunForm(parent, "Add item", form, [&]()
    {
        const std::string name = item->currentText().toStdString();
        for (const std::unique_ptr<Item>& i : campaign.GetItems())
        {
            if (i->GetName() == name)
                throw std::invalid_argument("This item is already in the campaign");
        }
        campaign.AddItem(CreateDefaultItem(name, campaign.NextItemID()));
    });
}

// ---- Quest ----

bool AddQuestForm(QWidget* parent, Campaign& campaign)
{
    QLineEdit* title = new QLineEdit;
    QPlainTextEdit* description = new QPlainTextEdit;

    QFormLayout* form = new QFormLayout;
    form->addRow("Title", title);
    form->addRow("Description", description);

    return RunForm(parent, "Add quest", form, [&]()
    {
        campaign.AddQuest(std::make_unique<Quest>(ReadName(title), description->toPlainText().toStdString()));
    });
}
