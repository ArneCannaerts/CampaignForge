#include "ui/characterform.h"
#include "ui/characterdialog.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "character/playercharacter.h"
#include "combat/ability.h"
#include "mechanics/check.h"
#include "mechanics/ruleset/ruleset.h"
#include "ui/cards.h"
#include "ui/icons.h"
#include "ui/portrait.h"
#include "ui/storydialogs.h"
#include "ui/uihelpers.h"

namespace cforge
{

CharacterDialog::CharacterDialog(PlayerCharacter& character, const std::vector<PlayerCharacter*>& others,
                                 const Ruleset& rules, QWidget* parent)
    : Panel(ToQt(character.GetInfo().name), parent), character(character), others(others), rules(rules)
{
    setMinimumSize(860, 680);

    info = new QLabel;
    info->setTextFormat(Qt::RichText);
    info->setWordWrap(true);
    portrait = new QLabel;
    abilities = new QLabel;
    abilities->setTextFormat(Qt::PlainText);
    abilities->setWordWrap(true);
    abilities->setAlignment(Qt::AlignTop);
    QLabel* backstory = new QLabel(ToQt(character.GetBackstory()));
    backstory->setTextFormat(Qt::PlainText);
    backstory->setWordWrap(true);
    backstory->setAlignment(Qt::AlignTop);
    items = new QListWidget;
    items->setIconSize({32, 32});
    itemDetails = new QLabel;
    itemDetails->setTextFormat(Qt::PlainText);
    itemDetails->setWordWrap(true);

    QPushButton* equipButton = new QPushButton("Equip / take off");
    QPushButton* useButton = new QPushButton("Use");
    QPushButton* giveButton = new QPushButton("Give");
    QPushButton* throwButton = new QPushButton("Throw away");
    QPushButton* closeButton = new QPushButton("Close");
    QPushButton* pictureButton = new QPushButton("Own picture");
    pictureButton->setAutoDefault(false);
    connect(pictureButton, &QPushButton::clicked, this, &CharacterDialog::ChoosePicture);
    QPushButton* renameButton = new QPushButton("Rename");
    renameButton->setAutoDefault(false);
    connect(renameButton, &QPushButton::clicked, this, [this]()
    {
        if (RenameCharacter(this, this->character))
            Refresh();
    });
    spendButton = new QPushButton;
    spendButton->setAutoDefault(false);
    connect(spendButton, &QPushButton::clicked, this, [this]()
    {
        SpendStatPoints(this, this->character, this->rules);
        Refresh();
    });
    QPushButton* keepButton = new QPushButton("Save to my characters");
    keepButton->setAutoDefault(false);
    connect(keepButton, &QPushButton::clicked, this, [this]()
    {
        if (SaveToMyCharacters(this, this->character))
            ShowMessage(this, "Saved", "The character can now be used in other campaigns.");
    });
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

    QWidget* inventory = new QWidget;
    QVBoxLayout* inventoryLayout = new QVBoxLayout(inventory);
    inventoryLayout->addWidget(items, 1);
    inventoryLayout->addWidget(itemDetails);
    inventoryLayout->addLayout(buttons);

    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(inventory, "Inventory");
    tabs->addTab(abilities, "Abilities");
    tabs->addTab(backstory, "Backstory");
    for (QLabel* text : {abilities, backstory})
        text->setMargin(12);

    QVBoxLayout* picture = new QVBoxLayout;
    picture->addWidget(portrait);
    picture->addWidget(pictureButton);
    picture->addWidget(renameButton);
    picture->addWidget(keepButton);
    picture->addWidget(spendButton);
    QHBoxLayout* top = new QHBoxLayout;
    top->addLayout(picture);
    top->addWidget(info, 1);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(tabs, 1);
    layout->addWidget(closeButton, 0, Qt::AlignRight);

    Refresh();
}

void CharacterDialog::Refresh()
{
    portrait->setPixmap(PortraitFor(character, 180));
    spendButton->setVisible(character.GetStatPoints() > 0);
    spendButton->setText("Spend stat points (" + QString::number(character.GetStatPoints()) + ")");
    // The names below come from the rules, so there is nothing to escape
    auto fact = [](const QString& name, const QString& value)
    {
        return "<span style='color:#7a1f12; font-weight:600'>" + name + "</span> " + value;
    };
    QString text = "<i>Level " + QString::number(character.GetLevel()) + " " + ToQt(ToString(character.GetRace())) + " "
                   + ToQt(ToString(character.GetCharacterClass())) + "</i>" + CardLine()
                   + fact("Armor Class", QString::number(rules.ArmorClass(character))) + " &nbsp; "
                   + fact("Hit Points", QString::number(character.GetHealth()) + "/" + QString::number(character.GetMaxHealth())) + " &nbsp; "
                   + fact("Proficiency", "+" + QString::number(rules.ProficiencyBonus(character.GetLevel()))) + " &nbsp; "
                   + fact("XP", QString::number(character.GetXP()));
    if (character.GetLevel() < rules.MaxLevel())
        text += " (next level at " + QString::number(rules.XpForLevel(character.GetLevel() + 1)) + ")";
    text += StatBoxes(character, rules);
    QStringList skills;
    for (const Skill skill : {Skill::ATHLETICS, Skill::STEALTH, Skill::INVESTIGATION, Skill::SURVIVAL, Skill::PERSUASION, Skill::INTIMIDATION})
    {
        const int bonus = SkillBonus(character, skill, rules);
        const QString name = ToQt(ToString(skill)) + " " + (bonus >= 0 ? "+" : "") + QString::number(bonus);
        skills.append(IsTrained(character.GetCharacterClass(), skill) ? "<b>" + name + "</b>" : name);   // like the filled dots on a sheet
    }
    text += fact("Skills", skills.join(", "));
    const Inventory& inventory = character.GetInventory();
    text += "<br>" + fact("Carries", QString::number(inventory.CalcWeight()) + " of " + QString::number(inventory.GetMaxWeight()) + " pounds")
            + (inventory.IsOverWeight() ? " (too heavy!)" : "") + (character.HasInspiration() ? " &nbsp; <b>Inspired!</b>" : "");
    info->setText(text);

    text.clear();
    for (const Ability& ability : rules.Abilities(character.GetCharacterClass(), character.GetLevel()))
    {
        const int uses = MaxUses(ability, character.GetLevel());
        text += ToQt(ability.name) + (ability.isBonus ? ", bonus action" : "");
        if (uses > 0)
            text += ", " + QString::number(std::max(0, uses - character.GetUses(ability.name))) + " of " + QString::number(uses)
                    + " left until you rest";
        text += "\n" + ToQt(ability.description) + "\n\n";
    }
    abilities->setText(text);

    const int row = items->currentRow();
    shownItems.clear();
    for (const auto& [id, item] : inventory.GetItems())
        shownItems.push_back(id);
    std::sort(shownItems.begin(), shownItems.end());

    items->clear();
    for (ItemID id : shownItems)
        items->addItem(new QListWidgetItem(IconFor(*inventory.GetItem(id)),
                                           ToQt(inventory.GetItem(id)->GetName())
                                               + (character.GetLoadout().IsEquipped(id) ? " (equipped)" : "")));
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

    std::vector<Option> options;
    for (const PlayerCharacter* other : others)
        options.push_back({ToQt(other->GetInfo().name), PortraitFor(*other, 40)});
    const int choice = AskChoice(this, "Give item", "Who gets this: " + ToQt(item->GetName()) + "?", options);
    if (choice < 0)
        return;

    others[choice]->AddCopy(*item);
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

void CharacterDialog::ChoosePicture()
{
    const QString picture = UploadPicture(this);
    if (picture.isEmpty())
        return;
    character.SetIcon(picture.toStdString());
    Refresh();
}

} // namespace cforge
