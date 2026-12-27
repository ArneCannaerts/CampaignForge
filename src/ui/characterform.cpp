#include "ui/characterform.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>
#include <vector>

#include "campaign/campaign.h"
#include "mechanics/dice/dice.h"
#include "ui/uihelpers.h"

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

std::unique_ptr<PlayerCharacter> CreateCharacterForm(QWidget* parent, const Campaign& campaign)
{
    const StatMethod method = campaign.GetStatMethod();
    const Ruleset& rules = campaign.GetRuleset();

    QDialog dialog(parent);
    dialog.setWindowTitle("Create character");
    dialog.setMinimumWidth(420);

    QLineEdit* name = new QLineEdit;
    QSpinBox* age = new QSpinBox;
    age->setRange(1, 1000);
    age->setValue(25);
    QComboBox* race = MakeEnumBox(CharacterRace::TIEFLING);
    QComboBox* characterClass = MakeEnumBox(CharacterClass::WIZARD);
    QPlainTextEdit* backstory = new QPlainTextEdit;
    backstory->setMaximumHeight(100);

    QFormLayout* form = new QFormLayout;
    form->addRow("Name", name);
    form->addRow("Age", age);
    form->addRow("Race", race);
    form->addRow("Class", characterClass);
    form->addRow("Backstory", backstory);

    // The six stats, in the order of the StatType enum
    std::vector<QSpinBox*> stats;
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
        form->addRow(ToQt(ToString(static_cast<StatType>(i))), box);
    }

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
    layout->addLayout(form);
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

        // The health depends on constitution, so calculate it again now the stats are known
        const int health = rules.MaxHealth(*c);
        c->SetMaxHealth(health);
        c->SetHealth(health);

        // 5e: you can carry 15 pounds for every point of strength
        c->SetMaxWeight(15.0f * c->GetStat(StatType::STRENGTH));
        for (ItemID id : campaign.GetStartingItems())
            c->Equip(c->AddCopy(*campaign.GetItem(id)));   // does nothing if it can't be worn or held

        result = std::move(c);
        dialog.accept();
    });

    dialog.exec();
    return result;
}
