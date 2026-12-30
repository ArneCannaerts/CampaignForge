#ifndef CHARACTERDIALOG_H
#define CHARACTERDIALOG_H

#include <vector>

#include "inventory/item.h"
#include "ui/panel.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace cforge
{

class PlayerCharacter;
class Ruleset;

// Shows one character while playing: the portrait, stats, inventory, abilities and backstory. Items can be equipped, used, given
// to another player or thrown away.
class CharacterDialog : public Panel
{
    Q_OBJECT

public:
    // 'others' are the characters an item can be given to
    CharacterDialog(PlayerCharacter& character, const std::vector<PlayerCharacter*>& others, const Ruleset& rules,
                    QWidget* parent = nullptr);

private:
    void Refresh();
    const Item* SelectedItem() const;   // null if nothing is selected

    void EquipOrTakeOff();
    void Use();
    void Give();
    void ThrowAway();
    void ChoosePicture();

    PlayerCharacter& character;
    std::vector<PlayerCharacter*> others;
    const Ruleset& rules;

    std::vector<ItemID> shownItems;   // the item of every row in the list
    QLabel* portrait = nullptr;
    QPushButton* spendButton = nullptr;
    QLabel* info = nullptr;
    QLabel* abilities = nullptr;
    QListWidget* items = nullptr;
    QLabel* itemDetails = nullptr;
};

} // namespace cforge

#endif // CHARACTERDIALOG_H
