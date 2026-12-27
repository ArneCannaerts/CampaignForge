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
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "content/defaultoptions.h"
#include "effect/healeffect.h"
#include "inventory/armor.h"
#include "inventory/consumable.h"
#include "inventory/material.h"
#include "inventory/weapon.h"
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

// Shows a form with OK and Cancel. OK calls 'add'; if that throws, the message is shown and the
// form stays open so the mistake can be fixed.
static bool RunForm(QWidget* parent, const QString& title, QFormLayout* fields, std::function<void()> add,
                    const QString& okText = "OK")
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(420);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(okText);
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
        for (const std::unique_ptr<Item>& item : campaign.GetItems())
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

void BiomeDetailsForm(QWidget* parent, Biome& biome)
{
    QLineEdit* name = new QLineEdit(ToQt(biome.GetName()));
    QFormLayout* form = new QFormLayout;
    form->addRow("Name", name);

    RunForm(parent, "Details of " + ToQt(biome.GetName()), form, [&]() { biome.SetName(ReadName(name)); },
            "Save details");
}

// ---- Point of interest ----

// The position of a place can only be inside its biome
static void LimitToBiome(const Biome& biome, QSpinBox* x, QSpinBox* y)
{
    const Coordinate topLeft = biome.GetArea().GetTopLeft();
    const Coordinate bottomRight = biome.GetArea().GetBottomRight();
    x->setRange(topLeft.x, bottomRight.x);
    y->setRange(bottomRight.y, topLeft.y);
}

bool AddPoiForm(QWidget* parent, Campaign& campaign)
{
    const std::vector<std::unique_ptr<Biome>>& biomes = campaign.GetMap().GetBiomes();

    QComboBox* biome = new QComboBox;
    for (const std::unique_ptr<Biome>& b : biomes)
        biome->addItem(ToQt(b->GetName()));
    QComboBox* kind = MakeEnumBox(POIKind::DUNGEON);
    QLineEdit* name = new QLineEdit;
    QSpinBox* x = new QSpinBox;
    QSpinBox* y = new QSpinBox;

    QFormLayout* form = new QFormLayout;
    form->addRow("Biome", biome);
    form->addRow("Kind", kind);
    form->addRow("Name", name);
    form->addRow("Position x", x);
    form->addRow("Position y", y);

    // The position starts in the middle of the chosen biome
    auto showBiome = [&]()
    {
        LimitToBiome(*biomes[biome->currentIndex()], x, y);
        x->setValue((x->minimum() + x->maximum()) / 2);
        y->setValue((y->minimum() + y->maximum()) / 2);
    };
    QObject::connect(biome, &QComboBox::currentIndexChanged, form, showBiome);
    showBiome();

    POI* added = nullptr;
    const bool ok = RunForm(parent, "Add place, step 1 of 2: general", form, [&]()
    {
        const std::string poiName = ReadName(name);
        const Coordinate position{x->value(), y->value()};
        const Biome* inBiome = biomes[biome->currentIndex()].get();

        std::unique_ptr<POI> poi;
        switch (PickedEnum<POIKind>(kind))
        {
        case POIKind::CITY: poi = std::make_unique<City>(poiName, position, inBiome); break;
        case POIKind::CASTLE: poi = std::make_unique<Castle>(poiName, position, inBiome); break;
        case POIKind::DUNGEON: poi = std::make_unique<Dungeon>(poiName, position, inBiome); break;
        }
        added = &campaign.GetMap().AddPoi(std::move(poi));
    }, "Next");

    if (ok)
        PoiDetailsForm(parent, campaign, *added);
    return ok;
}

void PoiDetailsForm(QWidget* parent, Campaign& campaign, POI& poi)
{
    QFormLayout* form = new QFormLayout;
    QLineEdit* name = new QLineEdit(ToQt(poi.GetName()));
    form->addRow("Name", name);

    QSpinBox* x = MakeNumberField(-20000, 20000, poi.GetCoordinates().x);
    QSpinBox* y = MakeNumberField(-20000, 20000, poi.GetCoordinates().y);
    if (poi.GetBiome() != nullptr)
        LimitToBiome(*poi.GetBiome(), x, y);
    form->addRow("Position x", x);
    form->addRow("Position y", y);

    // Each kind of place has its own fields, the others stay null
    QSpinBox* number = nullptr;   // population, guards or difficulty
    QComboBox* ruler = nullptr;
    TickList* enemies = nullptr;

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
        enemies = new TickList("New enemy", [&]() { return CharacterNames(campaign, true); },
                               [&]() { return AddEnemyForm(enemies, campaign); });
        const std::vector<Character*> all = GetCharacters(campaign, true);
        for (int i = 0; i < static_cast<int>(all.size()); i++)
        {
            if (dungeon.RefersTo(*all[i]))
                enemies->Tick(i);
        }
        form->addRow("Enemies", enemies);
        break;
    }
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
    form->addRow("NPCs", residents);

    DropsField* drops = new DropsField(campaign, poi.GetDrops());
    form->addRow("Items to find", drops);

    RunForm(parent, "Details of " + ToQt(poi.GetName()), form, [&]()
    {
        poi.SetName(ReadName(name));
        poi.SetCoordinates({x->value(), y->value()});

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
            for (int i = 0; i < static_cast<int>(allEnemies.size()); i++)
            {
                Enemy& enemy = static_cast<Enemy&>(*allEnemies[i]);
                if (enemies->IsTicked(i))
                    dungeon.AddEnemy(enemy);
                else
                    dungeon.RemoveEnemy(enemy);
            }
            break;
        }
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

    QFormLayout* form = new QFormLayout;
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

    QFormLayout* form = new QFormLayout;
    form->addRow("Name", name);
    form->addRow("Age", age);
    form->addRow("Health", health);
    form->addRow("Role", role);
    form->addRow("Attitude", attitude);
    form->addRow("Gives quests", quests);

    RunForm(parent, "Details of " + ToQt(npc.GetInfo().name), form, [&]()
    {
        npc.SetName(ReadName(name));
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
        kind->addItem(ToQt(e.name) + " (challenge " + QString::number(e.challengeRating) + ")");
    if (campaign.IsCustom())
        kind->addItem("My own enemy");
    QLineEdit* name = new QLineEdit(ToQt(options[0].name));

    // Only for your own enemy
    QComboBox* race = MakeEnumBox(CharacterRace::TIEFLING);
    QComboBox* characterClass = MakeEnumBox(CharacterClass::WIZARD);
    QComboBox* challenge = MakeChallengeBox();
    QSpinBox* health = MakeNumberField(1, 10000, 10);
    QSpinBox* strength = MakeNumberField(1, 30, 10);
    QSpinBox* dexterity = MakeNumberField(1, 30, 10);
    QSpinBox* intelligence = MakeNumberField(1, 30, 10);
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

    QFormLayout* form = new QFormLayout;
    form->addRow("Enemy", kind);
    form->addRow("Name", name);
    const std::vector<std::pair<QString, QWidget*>> ownFields = {
        {"Race", race}, {"Class", characterClass}, {"Challenge", challenge}, {"Health", health},
        {"Strength", strength}, {"Dexterity", dexterity}, {"Intelligence", intelligence}, {"Weapon", weapon}};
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
        enemy.SetChallangeRating(option.challengeRating);
        enemy.SetMaxHealth(option.health);
        enemy.SetHealth(option.health);
        enemy.SetStat(StatType::STRENGTH, option.strength, rules);
        enemy.SetStat(StatType::DEXTERITY, option.dexterity, rules);
        enemy.SetStat(StatType::INTELLIGENCE, option.intelligence, rules);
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
    QSpinBox* health = MakeNumberField(1, 10000, enemy.GetMaxHealth());
    DropsField* drops = new DropsField(campaign, enemy.GetDrops());

    QFormLayout* form = new QFormLayout;
    form->addRow("Name", name);
    form->addRow("Health", health);
    form->addRow("Drops when defeated", drops);

    RunForm(parent, "Details of " + ToQt(enemy.GetInfo().name), form, [&]()
    {
        enemy.SetName(ReadName(name));
        enemy.SetMaxHealth(health->value());
        enemy.SetHealth(health->value());
        enemy.SetDrops(drops->GetDrops());
    }, "Save details");
}

// ---- Item ----

bool AddItemForm(QWidget* parent, Campaign& campaign)
{
    QComboBox* item = new QComboBox;
    for (const std::string& name : DefaultItemNames())
        item->addItem(ToQt(name));
    const int ownRow = item->count();
    if (campaign.IsCustom())
        item->addItem("My own item");

    // Only for your own item
    QComboBox* kind = new QComboBox;
    kind->addItems({"Weapon", "Armor", "Healing potion", "Something else"});
    QLineEdit* name = new QLineEdit;
    QLineEdit* description = new QLineEdit;
    QSpinBox* weight = MakeNumberField(0, 1000, 1);
    QSpinBox* value = MakeNumberField(0, 1000000, 1);
    QSpinBox* diceCount = MakeNumberField(1, 20, 1);
    QComboBox* die = new QComboBox;
    for (DiceTypes d : {DiceTypes::D4, DiceTypes::D6, DiceTypes::D8, DiceTypes::D10, DiceTypes::D12, DiceTypes::D20})
        die->addItem("d" + QString::number(static_cast<int>(d)), static_cast<int>(d));
    QSpinBox* bonus = MakeNumberField(0, 20, 0);
    QComboBox* damageType = MakeEnumBox(DamageTypes::TRUE_DAMAGE);
    QComboBox* category = MakeEnumBox(WeaponCategory::MAGIC);
    QCheckBox* twoHands = new QCheckBox;
    QCheckBox* dualWield = new QCheckBox;
    QSpinBox* armorClass = MakeNumberField(0, 20, 1);
    QComboBox* slot = MakeEnumBox(ArmorSlot::SHIELD);

    QFormLayout* form = new QFormLayout;
    form->addRow("Item", item);
    form->addRow("Kind", kind);
    form->addRow("Name", name);
    form->addRow("Description", description);
    form->addRow("Weight", weight);
    form->addRow("Value", value);
    form->addRow("Number of dice", diceCount);
    form->addRow("Dice", die);
    form->addRow("Bonus", bonus);
    form->addRow("Damage type", damageType);
    form->addRow("Category", category);
    form->addRow("Two-handed", twoHands);
    form->addRow("Can hold two of them", dualWield);
    form->addRow("Armor class bonus", armorClass);
    form->addRow("Worn on", slot);

    auto showFields = [&]()
    {
        const bool own = item->currentIndex() == ownRow;
        const bool weapon = own && kind->currentIndex() == 0;
        const bool armor = own && kind->currentIndex() == 1;
        const bool potion = own && kind->currentIndex() == 2;
        for (QWidget* field : std::vector<QWidget*>{kind, name, description, weight, value})
            form->setRowVisible(field, own);
        for (QWidget* field : std::vector<QWidget*>{diceCount, die, bonus})
            form->setRowVisible(field, weapon || potion);
        for (QWidget* field : std::vector<QWidget*>{damageType, category, twoHands, dualWield})
            form->setRowVisible(field, weapon);
        form->setRowVisible(armorClass, armor);
        form->setRowVisible(slot, armor);
    };
    QObject::connect(item, &QComboBox::currentIndexChanged, form, showFields);
    QObject::connect(kind, &QComboBox::currentIndexChanged, form, showFields);
    showFields();

    auto makeOwnItem = [&](ItemID id) -> std::unique_ptr<Item>
    {
        const DiceRoll dice(diceCount->value(), static_cast<DiceTypes>(die->currentData().toInt()), bonus->value());
        switch (kind->currentIndex())
        {
        case 0:
        {
            auto weapon = std::make_unique<Weapon>(id);
            weapon->SetDamage(dice);
            weapon->SetDamageType(PickedEnum<DamageTypes>(damageType));
            weapon->SetCategory(PickedEnum<WeaponCategory>(category));
            weapon->SetHandRequirement(twoHands->isChecked());
            weapon->SetCanDualWield(dualWield->isChecked());
            return weapon;
        }
        case 1:
        {
            auto armor = std::make_unique<Armor>(id);
            armor->SetArmorClassBonus(armorClass->value());
            armor->SetSlot(PickedEnum<ArmorSlot>(slot));
            if (armor->GetSlot() == ArmorSlot::SHIELD)
                armor->SetCategory(ArmorCategory::SHIELD);
            return armor;
        }
        case 2:
        {
            auto potion = std::make_unique<Consumable>(id);
            potion->AddEffect(std::make_unique<HealEffect>(dice));
            return potion;
        }
        default:
            return std::make_unique<Material>(id);
        }
    };

    return RunForm(parent, "Add item", form, [&]()
    {
        const bool own = item->currentIndex() == ownRow;
        const std::string itemName = own ? ReadName(name) : item->currentText().toStdString();
        for (const std::unique_ptr<Item>& i : campaign.GetItems())
        {
            if (i->GetName() == itemName)
                throw std::invalid_argument("This item is already in the campaign");
        }

        const ItemID id = campaign.NextItemID();
        if (!own)
        {
            campaign.AddItem(CreateDefaultItem(itemName, id));
            return;
        }
        std::unique_ptr<Item> ownItem = makeOwnItem(id);
        ownItem->SetName(itemName);
        ownItem->SetDesc(description->text().toStdString());
        ownItem->SetWeight(static_cast<float>(weight->value()));
        ownItem->SetValue(static_cast<float>(value->value()));
        campaign.AddItem(std::move(ownItem));
    });
}

// ---- Quest ----

// Add and Details use the same form. 'quest' is null when a new one is made.
static bool QuestForm(QWidget* parent, Campaign& campaign, Quest* quest)
{
    QLineEdit* title = new QLineEdit;
    QPlainTextEdit* description = new QPlainTextEdit;

    // Everyone who can be the target: the enemies, and the NPCs that want to fight
    std::vector<Character*> targets = GetCharacters(campaign, true);
    for (Character* c : GetCharacters(campaign, false))
    {
        if (static_cast<NPC*>(c)->GetAttitude() == CharacterAttitude::HOSTILE
            || (quest != nullptr && quest->GetTarget() == c))
            targets.push_back(c);
    }
    QComboBox* target = new QComboBox;
    target->addItem("Nobody, the players decide when it is done");
    for (const Character* c : targets)
        target->addItem(ToQt(c->GetInfo().name));

    if (quest != nullptr)
    {
        title->setText(ToQt(quest->GetTitle()));
        description->setPlainText(ToQt(quest->GetDescription()));
        for (std::size_t i = 0; i < targets.size(); i++)
        {
            if (targets[i] == quest->GetTarget())
                target->setCurrentIndex(static_cast<int>(i) + 1);
        }
    }

    QFormLayout* form = new QFormLayout;
    form->addRow("Title", title);
    form->addRow("Description", description);
    form->addRow("Who to defeat", target);

    return RunForm(parent, quest == nullptr ? "Add quest" : "Details of the quest", form, [&]()
    {
        const std::string text = ReadName(title);
        Quest& q = quest != nullptr ? *quest : campaign.AddQuest(std::make_unique<Quest>(text, ""));
        q.SetTitle(text);
        q.SetDescription(description->toPlainText().toStdString());
        q.SetTarget(target->currentIndex() > 0 ? targets[target->currentIndex() - 1] : nullptr);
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
