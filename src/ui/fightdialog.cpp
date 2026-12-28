#include "ui/fightdialog.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "character/playercharacter.h"
#include "ui/battleview.h"
#include "ui/dieview.h"
#include "ui/icons.h"
#include "ui/storydialogs.h"
#include "ui/uihelpers.h"

namespace cforge
{

FightDialog::FightDialog(const std::vector<Character*>& participants, const Ruleset& rules,
                         std::optional<BiomeKind> scenery, Surprise surprise,
                         const std::map<const Character*, QString>& playedBy, QWidget* parent)
    : Panel("", parent), encounter(rules), rules(rules), playedBy(playedBy)
{
    resize(parent != nullptr ? parent->window()->size() - QSize(24, 24) : QSize(1100, 720));

    for (Character* c : participants)
        encounter.AddParticipant(*c);
    if (surprise != Surprise::NOBODY)
        encounter.SurpriseSide(surprise == Surprise::PLAYERS);
    encounter.Start();

    view = new BattleView(encounter, scenery);
    turn = new QLabel;
    turn->setTextFormat(Qt::PlainText);
    QFont font = turn->font();
    font.setPointSize(14);
    turn->setFont(font);
    log = new QPlainTextEdit;
    log->setReadOnly(true);
    log->setFixedHeight(150);
    endTurnButton = new QPushButton("End turn");
    leaveButton = new QPushButton;
    QCheckBox* fast = new QCheckBox("Skip the animations");
    fast->setChecked(Speed::IsFast());
    connect(view, &BattleView::FighterClicked, this, [this](const Character* clicked)
    {
        for (Character* c : encounter.GetTurnOrder())
        {
            if (c == clicked && !c->EarnsXp() && c->IsAlive())
                target = c;
        }
        view->SetTarget(target);
    });
    connect(view, &BattleView::Played, this, [this]()
    {
        isShowing = false;
        log->appendPlainText(shown);   // only now, so the text doesn't tell it before the die does
        Advance();
    });
    connect(endTurnButton, &QPushButton::clicked, this, [this]()
    {
        encounter.NextTurn();
        Advance();
    });
    connect(leaveButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(fast, &QCheckBox::toggled, this, [](bool on) { Speed::SetFast(on); });

    actionRow = new QHBoxLayout;
    bonusRow = new QHBoxLayout;
    QHBoxLayout* turnRow = new QHBoxLayout;
    turnRow->addWidget(turn);
    turnRow->addStretch();
    turnRow->addWidget(fast);
    turnRow->addWidget(endTurnButton);
    turnRow->addWidget(leaveButton);

    QVBoxLayout* choices = new QVBoxLayout;
    choices->addLayout(turnRow);
    choices->addLayout(actionRow);
    choices->addLayout(bonusRow);
    choices->addStretch();
    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addLayout(choices, 3);
    bottom->addWidget(log, 2);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(view, 1);
    layout->addLayout(bottom);

    log->appendPlainText("Roll for initiative!");
    if (surprise == Surprise::OPPONENTS)
        log->appendPlainText("They didn't hear you coming! They do nothing in the first round.");
    else if (surprise == Surprise::PLAYERS)
        log->appendPlainText("They were waiting for you! You do nothing in the first round.");
    Advance();   // they may have the first turn
}

QString FightDialog::NameOf(const Character& character) const
{
    const QString name = ToQt(character.GetInfo().name);
    const auto player = playedBy.find(&character);
    return player != playedBy.end() && !player->second.isEmpty() ? player->second + " (" + name + ")" : name;
}

void FightDialog::reject()
{
    if (isOver)   // running away has its own button, the Esc key is too easy to hit
        accept();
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

Character* FightDialog::PickedTarget() const
{
    if (target != nullptr && target->IsAlive())
        return target;
    for (Character* c : encounter.GetTurnOrder())
    {
        if (!c->EarnsXp() && c->IsAlive())
            return c;
    }
    return nullptr;
}

// ---- What the players can do ----

void FightDialog::Attack()
{
    encounter.AttackWithWeapons(*PickedTarget());
    Advance();
}

void FightDialog::Use(const Ability& ability, Character* chosen)
{
    encounter.UseAbility(ability, chosen);
    Advance();
}

void FightDialog::UseItem()
{
    Character& actor = encounter.CurrentActor();
    std::vector<ItemID> ids;
    std::vector<Option> options;
    for (const auto& [id, item] : actor.GetInventory().GetItems())
    {
        if (item->GetType() != ItemType::CONSUMABLE)
            continue;
        ids.push_back(id);
        options.push_back({ToQt(item->GetName()), IconFor(*item)});
    }
    if (ids.empty())
    {
        ShowError(this, "You have nothing to use.");
        return;
    }

    const int choice = AskChoice(this, "Use item", "What does " + ToQt(actor.GetInfo().name) + " use?", options);
    if (choice < 0)
        return;

    const ItemID id = ids[choice];
    const std::string itemName = actor.GetInventory().GetItem(id)->GetName();   // it may be gone after using it
    const int before = actor.GetHealth();
    try
    {
        actor.UseItem(id, rules);
    }
    catch (const std::logic_error& error)
    {
        ShowError(this, ToQt(error.what()));
        return;
    }
    encounter.SpendAction();

    FightEvent event;
    event.actor = event.target = &actor;
    event.healing = std::max(0, actor.GetHealth() - before);
    event.damage = std::max(0, before - actor.GetHealth());
    event.healthAfter = actor.GetHealth();
    event.text = actor.GetInfo().name + " uses " + itemName
                 + (event.healing > 0 ? " and heals " + std::to_string(event.healing) + " health" : "");
    waiting.push_back(event);
    Advance();
}

// ---- The course of the fight ----

void FightDialog::Advance()
{
    while (!isShowing && !isOver)
    {
        for (const FightEvent& event : encounter.TakeEvents())
            waiting.push_back(event);
        if (!waiting.empty())
        {
            const FightEvent event = waiting.front();
            waiting.erase(waiting.begin());
            if (Speed::IsFast())
            {
                log->appendPlainText(ToQt(event.text));
                view->ShowNow(event);
            }
            else
            {
                isShowing = true;
                shown = ToQt(event.text);
                view->Play(event);
            }
            continue;
        }

        if (encounter.IsFinished() || PlayersLost())
        {
            FinishFight();
            continue;
        }

        const Character& actor = encounter.CurrentActor();
        if (!actor.EarnsXp())
        {
            encounter.PlayOpponentTurn();
            encounter.NextTurn();
            continue;
        }
        if (!actor.IsAlive() && encounter.IsDying(actor))
            break;   // the player rolls a death save

        // The turn ends by itself when there is nothing left to do
        const std::vector<Ability> abilities = encounter.GetAbilities(actor);
        const bool canDoSomething = encounter.HasAction()
                                    || std::any_of(abilities.begin(), abilities.end(),
                                                   [this](const Ability& a) { return encounter.WhyNot(a).empty(); });
        if (canDoSomething)
            break;
        encounter.NextTurn();
    }
    Refresh();
}

void FightDialog::FinishFight()
{
    isOver = true;
    if (PlayersLost())
    {
        view->SetBanner("Defeat");
        log->appendPlainText("Everyone is down. You lost this fight.");
        return;
    }

    view->SetBanner("Victory!");
    const int xp = encounter.DistributeXp();
    log->appendPlainText("You won! Everyone who is still standing gets " + QString::number(xp) + " XP.");
    for (Character* c : encounter.GetTurnOrder())
    {
        if (!c->EarnsXp())
            continue;
        if (!c->IsAlive())
        {
            c->SetHealth(1);   // the others help them up when the fight is over
            log->appendPlainText(ToQt(c->GetInfo().name) + " gets back up with 1 health.");
        }
        while (c->LevelUp(rules))
        {
            log->appendPlainText(ToQt(c->GetInfo().name) + " is now level " + QString::number(c->GetLevel()) + "!");
            for (const Ability& a : encounter.GetAbilities(*c))
            {
                if (a.level == c->GetLevel())
                    log->appendPlainText("New ability: " + ToQt(a.name) + ". " + ToQt(a.description));
            }
        }
    }
}

// ---- The buttons ----

QPushButton* FightDialog::AddButton(QHBoxLayout* row, const QString& text, const QString& hint, bool enabled)
{
    QPushButton* button = new QPushButton(text);
    button->setToolTip(hint);
    button->setEnabled(enabled);
    button->setAutoDefault(false);
    row->addWidget(button);
    return button;
}

void FightDialog::AddAbilityButton(const Ability& ability)
{
    const Character& actor = encounter.CurrentActor();
    const int left = encounter.UsesLeft(actor, ability);
    const QString problem = ToQt(encounter.WhyNot(ability));
    QPushButton* button = AddButton(ability.isBonus ? bonusRow : actionRow,
                                    ToQt(ability.name) + (left >= 0 ? " (" + QString::number(left) + ")" : ""),
                                    ToQt(ability.description) + (problem.isEmpty() ? "" : "\n" + problem),
                                    problem.isEmpty());
    if (ability.target == AbilityTarget::ALLY)
    {
        QMenu* menu = new QMenu(button);   // on whom?
        for (Character* ally : encounter.GetAllies(actor))
        {
            menu->addAction(ToQt(ally->GetInfo().name) + " (" + QString::number(ally->GetHealth()) + "/"
                                + QString::number(ally->GetMaxHealth()) + ")",
                            this, [this, ability, ally]() { Use(ability, ally); });
        }
        button->setMenu(menu);
    }
    else
        connect(button, &QPushButton::clicked, this, [this, ability]() { Use(ability, PickedTarget()); });
}

void FightDialog::Refresh()
{
    ClearRow(actionRow);
    ClearRow(bonusRow);
    target = PickedTarget();
    view->SetTarget(isOver ? nullptr : target);
    view->update();

    const Character& actor = encounter.CurrentActor();
    const bool canChoose = !isOver && !isShowing && actor.EarnsXp();
    endTurnButton->setVisible(canChoose && actor.IsAlive());
    leaveButton->setText(isOver ? "Close" : "Run away");
    leaveButton->setEnabled(isOver || canChoose);
    if (isOver)
        turn->setText("The fight is over");
    else
        turn->setText(NameOf(actor) + (canChoose && actor.IsAlive() ? ", what do you do?" : ""));
    if (!canChoose)
        return;

    if (!actor.IsAlive())
    {
        turn->setText(NameOf(actor) + " is down!");
        QPushButton* save = AddButton(actionRow, "Roll a death save",
                                      "10 or more is a success. 3 successes and you are stable, 3 failures and you are out of this fight.",
                                      true);
        connect(save, &QPushButton::clicked, this, [this]()
        {
            encounter.RollDeathSave();
            encounter.NextTurn();
            Advance();
        });
        actionRow->addStretch();
        return;
    }

    actionRow->addWidget(new QLabel("Action:"));
    bonusRow->addWidget(new QLabel("Bonus action:"));
    connect(AddButton(actionRow, "Attack", "Attack with the weapon in your hands", encounter.HasAction()),
            &QPushButton::clicked, this, &FightDialog::Attack);
    for (const Ability& ability : encounter.GetAbilities(actor))
        AddAbilityButton(ability);
    connect(AddButton(actionRow, "Dodge", "Attacks against you have disadvantage until your next turn", encounter.HasAction()),
            &QPushButton::clicked, this, [this]()
    {
        encounter.Dodge();
        Advance();
    });
    connect(AddButton(actionRow, "Use item", "Drink a potion", encounter.HasAction()), &QPushButton::clicked, this,
            &FightDialog::UseItem);

    // Only player characters earn XP, so the static_cast is safe
    PlayerCharacter& player = static_cast<PlayerCharacter&>(encounter.CurrentActor());
    if (player.HasInspiration())
    {
        connect(AddButton(bonusRow, "Use inspiration", "Your next attack has advantage. This doesn't cost an action.", true),
                &QPushButton::clicked, this, [this, &player]()
        {
            player.SetInspiration(false);
            encounter.AddCondition(player, Condition::ADVANTAGE);
            Refresh();
        });
    }
    actionRow->addStretch();
    bonusRow->addStretch();
}

} // namespace cforge
