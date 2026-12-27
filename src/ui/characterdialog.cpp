#include "ui/characterdialog.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "character/playercharacter.h"
#include "mechanics/ruleset/ruleset.h"
#include "ui/uihelpers.h"

CharacterDialog::CharacterDialog(PlayerCharacter& character, const std::vector<PlayerCharacter*>& others,
                                 const Ruleset& rules, QWidget* parent)
    : QDialog(parent), character(character), others(others), rules(rules)
{
    setWindowTitle(ToQt(character.GetInfo().name));
    setMinimumSize(560, 460);

    info = new QLabel;
    info->setTextFormat(Qt::PlainText);
    info->setWordWrap(true);
    items = new QListWidget;
    itemDetails = new QLabel;
    itemDetails->setTextFormat(Qt::PlainText);
    itemDetails->setWordWrap(true);

    QPushButton* equipButton = new QPushButton("Equip / take off");
    QPushButton* useButton = new QPushButton("Use");
    QPushButton* giveButton = new QPushButton("Give");
    QPushButton* throwButton = new QPushButton("Throw away");
    QPushButton* closeButton = new QPushButton("Close");
    giveButton->setEnabled(!others.empty());

    connect(items, &QListWidget::currentRowChanged, this, [this]()
    {
        const Item* item = SelectedItem();
        itemDetails->setText(item != nullptr ? ToQt(item->GetSummary()) : "");
    });
    connect(equipButton, &QPushButton::clicked, this, &CharacterDialog::EquipOrTakeOff);
    connect(useButton, &QPushButton::clicked, this, &CharacterDialog::Use);
    connect(giveButton, &QPushButton::clicked, this, &CharacterDialog::Give);
    connect(throwButton, &QPushButton::clicked, this, &CharacterDialog::ThrowAway);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    QHBoxLayout* buttons = new QHBoxLayout;
    for (QPushButton* button : {equipButton, useButton, giveButton, throwButton})
    {
        button->setAutoDefault(false);
        buttons->addWidget(button);
    }
    buttons->addStretch();
    buttons->addWidget(closeButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(info);
    layout->addWidget(new QLabel("Inventory"));
    layout->addWidget(items, 1);
    layout->addWidget(itemDetails);
    layout->addLayout(buttons);

    Refresh();
}

void CharacterDialog::Refresh()
{
    QString text = "Level " + QString::number(character.GetLevel()) + " " + ToQt(ToString(character.GetRace())) + " "
                   + ToQt(ToString(character.GetCharacterClass())) + "\nHealth: "
                   + QString::number(character.GetHealth()) + "/" + QString::number(character.GetMaxHealth())
                   + "    Armor class: " + QString::number(rules.ArmorClass(character)) + "    XP: "
                   + QString::number(character.GetXP());
    if (character.GetLevel() < rules.MaxLevel())
        text += " (next level at " + QString::number(rules.XpForLevel(character.GetLevel() + 1)) + ")";
    text += "\n";
    for (int i = 0; i < static_cast<int>(StatType::COUNT); i++)
    {
        const StatType stat = static_cast<StatType>(i);
        const int bonus = rules.StatModifier(character.GetStat(stat));
        text += ToQt(ToString(stat)) + " " + QString::number(character.GetStat(stat)) + " (" + (bonus >= 0 ? "+" : "")
                + QString::number(bonus) + ")    ";
    }
    const Inventory& inventory = character.GetInventory();
    text += "\nCarries " + QString::number(inventory.CalcWeight()) + " of " + QString::number(inventory.GetMaxWeight())
            + " pounds" + (inventory.IsOverWeight() ? " (too heavy!)" : "");
    info->setText(text);

    const int row = items->currentRow();
    shownItems.clear();
    for (const auto& [id, item] : inventory.GetItems())
        shownItems.push_back(id);
    std::sort(shownItems.begin(), shownItems.end());

    items->clear();
    for (ItemID id : shownItems)
        items->addItem(ToQt(inventory.GetItem(id)->GetName())
                       + (character.GetLoadout().IsEquipped(id) ? " (equipped)" : ""));
    items->setCurrentRow(std::min(row, items->count() - 1));
}

const Item* CharacterDialog::SelectedItem() const
{
    const int row = items->currentRow();
    if (row < 0 || row >= static_cast<int>(shownItems.size()))
        return nullptr;
    return character.GetInventory().GetItem(shownItems[row]);
}

void CharacterDialog::EquipOrTakeOff()
{
    const Item* item = SelectedItem();
    if (item == nullptr)
        return;

    if (!character.UnEquip(item->GetID()) && !character.Equip(item->GetID()))
        ShowError(this, item->IsEquippable()
                            ? "This doesn't fit: your hands or that spot are taken, or you aren't strong enough."
                            : "You can't wear or hold this.");
    Refresh();
}

void CharacterDialog::Use()
{
    const Item* item = SelectedItem();
    if (item == nullptr)
        return;
    if (item->GetType() != ItemType::CONSUMABLE)
    {
        ShowError(this, "You can only use things like potions.");
        return;
    }

    try
    {
        character.UseItem(item->GetID(), rules);
    }
    catch (const std::logic_error& error)   // for example a stat that can't go any higher
    {
        ShowError(this, ToQt(error.what()));
    }
    Refresh();
}

void CharacterDialog::Give()
{
    const Item* item = SelectedItem();
    if (item == nullptr)
        return;

    QStringList names;
    for (const PlayerCharacter* other : others)
        names.append(QString::number(names.size() + 1) + ". " + ToQt(other->GetInfo().name));

    bool ok = false;
    const QString name = QInputDialog::getItem(this, "Give item", "Who gets it?", names, 0, false, &ok);
    if (!ok)
        return;

    others[names.indexOf(name)]->AddCopy(*item);
    character.RemoveItem(item->GetID());
    Refresh();
}

void CharacterDialog::ThrowAway()
{
    const Item* item = SelectedItem();
    if (item == nullptr || !Confirm(this, "Throw away " + ToQt(item->GetName()) + "?"))
        return;

    character.RemoveItem(item->GetID());
    Refresh();
}
