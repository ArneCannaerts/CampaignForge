#include "ui/characterform.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <stdexcept>
#include <vector>

#include "campaign/campaign.h"
#include "combat/ability.h"
#include "inventory/weapon.h"
#include "mechanics/dice/dice.h"
#include "ui/panel.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"

namespace cforge
{

static constexpr int POINTS = 27;

// 4d6, drop the lowest die
static int RollStat()
{
    int total = 0;
    int lowest = 6;
    for (int i = 0; i < 4; i++)
    {
        const int roll = Dice::RollDice(DiceTypes::D6);
        total += roll;
        lowest = std::min(lowest, roll);
    }
    return total - lowest;
}

// What a stat costs when you divide points: 8 is free, up to 13 costs 1 each, 14 and 15 cost 2 each
static int PointCost(int stat)
{
    return stat <= 13 ? stat - 8 : 5 + (stat - 13) * 2;
}

static int PointsUsed(const std::vector<QSpinBox*>& stats)
{
    int used = 0;
    for (const QSpinBox* box : stats)
        used += PointCost(box->value());
    return used;
}

// The last step for every new character, when its stats are known
static void FinishCharacter(PlayerCharacter& c, const Campaign& campaign)
{
    const Ruleset& rules = campaign.GetRuleset();

    // The health depends on constitution, so calculate it again now the stats are known
    const int health = rules.MaxHealth(c);
    c.SetMaxHealth(health);
    c.SetHealth(health);

    // 5e: you can carry 15 pounds for every point of strength
    c.SetMaxWeight(15.0f * c.GetStat(StatType::STRENGTH));
    std::vector<ItemID> items;
    ItemID best = 0;   // the weapon that fits this character best
    int bestBonus = -100;
    for (ItemID id : campaign.GetStartingItems())
    {
        items.push_back(c.AddCopy(*campaign.GetItem(id)));
        const Item& item = *c.GetInventory().GetItem(items.back());
        if (item.GetType() != ItemType::WEAPON)
            continue;
        const int bonus = rules.AttackBonus(c, static_cast<const Weapon&>(item));
        if (bonus > bestBonus)
        {
            best = items.back();
            bestBonus = bonus;
        }
    }
    if (bestBonus > -100)
        c.Equip(best);   // first, so the others can't take its place
    for (ItemID id : items)
    {
        if (id != best)
            c.Equip(id);   // does nothing if it can't be worn or held
    }
}

// The stats from most to least important for a class. Constitution is always third or higher,
// because everybody needs health.
static std::vector<StatType> StatOrder(CharacterClass characterClass)
{
    const StatType STR = StatType::STRENGTH, DEX = StatType::DEXTERITY, CON = StatType::CONSTITUTION;
    const StatType INT = StatType::INTELLIGENCE, WIS = StatType::WISDOM, CHA = StatType::CHARISMA;
    switch (characterClass)
    {
    case CharacterClass::BARBARIAN:
    case CharacterClass::FIGHTER: return {STR, CON, DEX, WIS, CHA, INT};
    case CharacterClass::PALADIN: return {STR, CHA, CON, WIS, DEX, INT};
    case CharacterClass::MONK:
    case CharacterClass::RANGER: return {DEX, WIS, CON, STR, INT, CHA};
    case CharacterClass::ROGUE: return {DEX, CON, CHA, INT, WIS, STR};
    case CharacterClass::CLERIC:
    case CharacterClass::DRUID: return {WIS, CON, DEX, STR, INT, CHA};
    case CharacterClass::BARD:
    case CharacterClass::SORCERER:
    case CharacterClass::WARLOCK: return {CHA, DEX, CON, WIS, INT, STR};
    case CharacterClass::WIZARD: return {INT, DEX, CON, WIS, CHA, STR};
    case CharacterClass::UNSET: break;
    }
    return {STR, DEX, CON, INT, WIS, CHA};
}

static std::string PickText(const std::vector<const char*>& texts)
{
    return texts[QRandomGenerator::global()->bounded(static_cast<int>(texts.size()))];
}

std::unique_ptr<PlayerCharacter> GenerateCharacter(const Campaign& campaign)
{
    QRandomGenerator& random = *QRandomGenerator::global();
    const auto race = static_cast<CharacterRace>(random.bounded(static_cast<int>(CharacterRace::UNSET)));
    const auto characterClass = static_cast<CharacterClass>(random.bounded(static_cast<int>(CharacterClass::UNSET)));
    auto c = CharacterFactory::CreatePlayerCharacter(race, characterClass, campaign.GetRuleset());

    c->SetName(PickText({"Alaric", "Brenna", "Cedric", "Dagna", "Eldrin", "Faelar", "Garrick", "Hilda", "Isolde", "Jorund",
                         "Kethra", "Lorien", "Maelis", "Nyx", "Orin", "Perrin", "Quill", "Rowan", "Seraphine", "Thorin",
                         "Ulric", "Vex", "Wren", "Zara"})
               + " " + PickText({"Ashwood", "Blackthorn", "Copperkettle", "Dawnbringer", "Emberfall", "Frostbeard",
                                 "Greycloak", "Hollowhill", "Ironfist", "Moonwhisper", "Oakenshield", "Quickfoot",
                                 "Ravenscar", "Stormwind", "Thistledown", "Underbough"}));
    c->SetAge(random.bounded(20, 60));
    c->SetBackstory(PickText({"Grew up in a quiet village", "Was raised by travelling merchants", "Spent years in the city guard",
                              "Lost everything in a fire", "Learned the trade from an old master"})
                    + " and " + PickText({"left home to see the world", "is looking for a lost sibling", "has a debt to pay off",
                                          "wants to become a legend", "is running from an old enemy"})
                    + ". " + PickText({"Never says no to a good meal.", "Trusts animals more than people.", "Always carries a lucky coin.",
                                       "Is afraid of the dark, but won't admit it.", "Sings when things go wrong."}));

    // 15, 14, 13, 12, 10 and 8 cost exactly the 27 points of "divide points"
    std::vector<int> stats = {15, 14, 13, 12, 10, 8};
    if (campaign.GetStatMethod() == StatMethod::ROLL)
    {
        for (int& stat : stats)
            stat = RollStat();
        std::sort(stats.begin(), stats.end(), std::greater<int>());
    }
    const std::vector<StatType> order = StatOrder(characterClass);
    for (std::size_t i = 0; i < stats.size(); i++)
        c->SetStat(order[i], stats[i], campaign.GetRuleset());

    FinishCharacter(*c, campaign);
    return c;
}

std::unique_ptr<PlayerCharacter> CreateCharacterForm(QWidget* parent, const Campaign& campaign, std::string& player)
{
    const StatMethod method = campaign.GetStatMethod();
    const Ruleset& rules = campaign.GetRuleset();

    Panel dialog("Create character", parent);
    dialog.setMinimumWidth(720);

    QLineEdit* name = new QLineEdit;
    QSpinBox* age = new QSpinBox;
    age->setRange(1, 1000);
    age->setValue(25);
    QComboBox* race = MakeEnumBox(CharacterRace::TIEFLING);
    QComboBox* characterClass = MakeEnumBox(CharacterClass::WIZARD);
    QPlainTextEdit* backstory = new QPlainTextEdit;
    backstory->setFixedHeight(80);

    QFormLayout* form = new QFormLayout;
    QLineEdit* playerName = new QLineEdit;
    playerName->setPlaceholderText("Your real name");
    form->addRow("Who plays this?", playerName);
    form->addRow("Name", name);
    form->addRow("Age", age);
    form->addRow("Race", race);
    form->addRow("Class", characterClass);
    form->addRow("Backstory", backstory);

    // The six stats, in the order of the StatType enum
    std::vector<QSpinBox*> stats;
    QGridLayout* statGrid = new QGridLayout;   // two next to each other, so the page fits on a small screen
    statGrid->setColumnStretch(1, 1);
    statGrid->setColumnStretch(3, 1);
    for (int i = 0; i < static_cast<int>(StatType::COUNT); i++)
    {
        QSpinBox* box = new QSpinBox;
        switch (method)
        {
        case StatMethod::ROLL:
            box->setRange(3, 18);
            box->setValue(RollStat());
            box->setReadOnly(true);   // only the dice decide
            box->setButtonSymbols(QAbstractSpinBox::NoButtons);
            break;
        case StatMethod::POINT_BUY:
            box->setRange(8, 15);
            break;
        case StatMethod::MANUAL:
            box->setRange(1, 20);
            box->setValue(10);
            break;
        }
        stats.push_back(box);
        QLabel* label = new QLabel(ToQt(ToString(static_cast<StatType>(i))));
        label->setBuddy(box);
        statGrid->addWidget(label, i / 2, i % 2 * 2);
        statGrid->addWidget(box, i / 2, i % 2 * 2 + 1);
    }

    form->addRow(statGrid);

    if (method == StatMethod::ROLL)
    {
        QPushButton* roll = new QPushButton("Roll again");
        roll->setAutoDefault(false);   // so Enter in a text field doesn't roll
        QObject::connect(roll, &QPushButton::clicked, &dialog, [&stats]()
        {
            for (QSpinBox* box : stats)
                box->setValue(RollStat());
        });
        form->addRow("", roll);
    }
    else if (method == StatMethod::POINT_BUY)
    {
        QLabel* pointsLeft = new QLabel;
        auto showPoints = [&stats, pointsLeft]()
        {
            pointsLeft->setText(QString::number(POINTS - PointsUsed(stats)) + " of " + QString::number(POINTS));
        };
        for (QSpinBox* box : stats)
            QObject::connect(box, &QSpinBox::valueChanged, &dialog, showPoints);
        showPoints();
        form->addRow("Points left", pointsLeft);
    }

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    // Next to the form: how the character looks and what it can do, right when something is picked
    QLabel* picture = new QLabel;
    QLabel* about = new QLabel;
    about->setWordWrap(true);
    about->setFixedWidth(260);
    auto showCharacter = [=, &rules]()
    {
        const CharacterClass picked = PickedEnum<CharacterClass>(characterClass);
        auto c = CharacterFactory::CreatePlayerCharacter(PickedEnum<CharacterRace>(race), picked, rules);
        if (!name->text().trimmed().isEmpty())
            c->SetName(name->text().trimmed().toStdString());   // the face depends on it
        picture->setPixmap(PortraitFor(*c, 180));
        QString text;
        for (const Ability& a : ClassAbilities(picked, 1))
            text += "<b>" + ToQt(a.name) + "</b><br>" + ToQt(a.description) + "<br><br>";
        about->setText("<i>What you can do</i><br><br>" + text);
    };
    QObject::connect(race, &QComboBox::currentIndexChanged, &dialog, showCharacter);
    QObject::connect(characterClass, &QComboBox::currentIndexChanged, &dialog, showCharacter);
    QObject::connect(name, &QLineEdit::editingFinished, &dialog, showCharacter);
    showCharacter();

    QVBoxLayout* preview = new QVBoxLayout;
    preview->addWidget(picture, 0, Qt::AlignHCenter);
    preview->addWidget(about, 1, Qt::AlignTop);
    QHBoxLayout* page = new QHBoxLayout;
    page->setSpacing(24);
    page->addLayout(form, 1);
    page->addLayout(preview);
    layout->addLayout(page);
    layout->addWidget(buttons);

    std::unique_ptr<PlayerCharacter> result;
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]()
    {
        if (method == StatMethod::POINT_BUY && PointsUsed(stats) > POINTS)
        {
            ShowError(&dialog, "You used more points than you have.");
            return;
        }
        if (name->text().trimmed().isEmpty() || backstory->toPlainText().trimmed().isEmpty())
        {
            ShowError(&dialog, "A character needs a name and a backstory.");
            return;
        }

        auto c = CharacterFactory::CreatePlayerCharacter(PickedEnum<CharacterRace>(race),
                                                         PickedEnum<CharacterClass>(characterClass), rules);
        c->SetName(name->text().trimmed().toStdString());
        c->SetAge(age->value());
        c->SetBackstory(backstory->toPlainText().trimmed().toStdString());
        for (int i = 0; i < static_cast<int>(stats.size()); i++)
            c->SetStat(static_cast<StatType>(i), stats[i]->value(), rules);

        FinishCharacter(*c, campaign);
        player = playerName->text().trimmed().toStdString();
        result = std::move(c);
        dialog.accept();
    });

    dialog.exec();
    return result;
}

} // namespace cforge
