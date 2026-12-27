#include "ui/fightdialog.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "character/character.h"
#include "ui/uihelpers.h"

FightDialog::FightDialog(const std::vector<Character*>& participants, const Ruleset& rules, QWidget* parent)
    : QDialog(parent), encounter(rules), rules(rules)
{
    setWindowTitle("Fight");
    setMinimumSize(560, 460);

    turn = new QLabel;
    turn->setTextFormat(Qt::PlainText);
    fighters = new QListWidget;
    log = new QPlainTextEdit;
    log->setReadOnly(true);
    attackButton = new QPushButton("Attack");
    itemButton = new QPushButton("Use item");
    leaveButton = new QPushButton;
    connect(attackButton, &QPushButton::clicked, this, &FightDialog::Attack);
    connect(itemButton, &QPushButton::clicked, this, &FightDialog::UseItem);
    connect(leaveButton, &QPushButton::clicked, this, &QDialog::accept);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(attackButton);
    buttons->addWidget(itemButton);
    buttons->addStretch();
    buttons->addWidget(leaveButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(turn);
    layout->addWidget(fighters, 1);
    layout->addWidget(log, 1);
    layout->addLayout(buttons);

    for (Character* c : participants)
        encounter.AddParticipant(*c);
    encounter.Start();
    OpponentsPlay();   // they may have the first turn
}

bool FightDialog::PlayersLost() const
{
    const std::vector<Character*>& all = encounter.GetTurnOrder();
    return std::none_of(all.begin(), all.end(), [](const Character* c) { return c->EarnsXp() && c->IsAlive(); });
}

bool FightDialog::PlayersWon() const
{
    return encounter.IsFinished() && !PlayersLost();
}

void FightDialog::Attack()
{
    const int row = fighters->currentRow();
    Character* target = row >= 0 ? encounter.GetTurnOrder()[row] : nullptr;
    if (target == nullptr || target->EarnsXp() || !target->IsAlive())
    {
        ShowError(this, "Select an opponent who is still standing.");
        return;
    }
    log->appendPlainText(ToQt(encounter.AttackWithAllWeapons(*target)));
    EndTurn();
}

void FightDialog::UseItem()
{
    Character& actor = encounter.CurrentActor();
    std::vector<ItemID> ids;
    QStringList names;
    for (const auto& [id, item] : actor.GetInventory().GetItems())
    {
        if (item->GetType() != ItemType::CONSUMABLE)
            continue;
        ids.push_back(id);
        names.append(QString::number(names.size() + 1) + ". " + ToQt(item->GetName()));
    }
    if (ids.empty())
    {
        ShowError(this, "You have nothing to use.");
        return;
    }

    bool ok = false;
    const QString name = QInputDialog::getItem(this, "Use item", "Item:", names, 0, false, &ok);
    if (!ok)
        return;

    const ItemID id = ids[names.indexOf(name)];
    const std::string itemName = actor.GetInventory().GetItem(id)->GetName();   // it may be gone after using it
    try
    {
        actor.UseItem(id, rules);
    }
    catch (const std::logic_error& error)
    {
        ShowError(this, ToQt(error.what()));
        return;
    }
    log->appendPlainText(ToQt(actor.GetInfo().name + " uses " + itemName));
    EndTurn();
}

void FightDialog::EndTurn()
{
    encounter.NextTurn();
    OpponentsPlay();
}

void FightDialog::OpponentsPlay()
{
    while (!encounter.IsFinished() && !PlayersLost() && !encounter.CurrentActor().EarnsXp())
    {
        Character* target = encounter.PickTarget();
        if (target != nullptr)
            log->appendPlainText(ToQt(encounter.AttackWithAllWeapons(*target)));
        encounter.NextTurn();
    }

    if (PlayersWon())
    {
        const int xp = encounter.DistributeXp();
        log->appendPlainText("You won! Everyone who is still standing gets " + QString::number(xp) + " XP.");
        for (Character* c : encounter.GetTurnOrder())
        {
            while (c->IsAlive() && c->LevelUp(rules))
                log->appendPlainText(ToQt(c->GetInfo().name) + " is now level " + QString::number(c->GetLevel()) + "!");
        }
    }
    else if (PlayersLost())
        log->appendPlainText("Everyone is down. You lost this fight.");

    Refresh();
}

void FightDialog::Refresh()
{
    const bool over = encounter.IsFinished() || PlayersLost();
    turn->setText(over ? "The fight is over"
                       : "Round " + QString::number(encounter.GetRound()) + ": "
                             + ToQt(encounter.CurrentActor().GetInfo().name) + "'s turn");
    attackButton->setEnabled(!over);
    itemButton->setEnabled(!over);
    leaveButton->setText(over ? "Close" : "Run away");

    // Keep the selected target, or move to the first opponent who is still standing
    const std::vector<Character*>& all = encounter.GetTurnOrder();
    int selected = fighters->currentRow();
    if (selected < 0 || !all[selected]->IsAlive())
    {
        const auto next = std::find_if(all.begin(), all.end(),
                                       [](const Character* c) { return !c->EarnsXp() && c->IsAlive(); });
        selected = next == all.end() ? -1 : static_cast<int>(next - all.begin());
    }

    fighters->clear();
    for (const Character* c : all)
        fighters->addItem(ToQt(c->GetInfo().name) + (c->EarnsXp() ? " (player)" : "")
                          + (c->IsAlive() ? ": " + QString::number(c->GetHealth()) + "/"
                                                + QString::number(c->GetMaxHealth()) + " health"
                                          : ": defeated"));
    fighters->setCurrentRow(selected);
}
