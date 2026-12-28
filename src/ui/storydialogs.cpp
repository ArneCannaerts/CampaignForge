#include "ui/storydialogs.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include "character/npc.h"
#include "character/playercharacter.h"
#include "ui/dieview.h"
#include "ui/panel.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"

namespace cforge
{

static QLabel* MakeText(const QString& text)
{
    QLabel* label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

// A button for every option, under each other. The dialog closes with the number of the option + 1.
static void AddOptions(QDialog& dialog, QVBoxLayout* layout, const std::vector<Option>& options)
{
    for (int i = 0; i < static_cast<int>(options.size()); i++)
    {
        QPushButton* button = new QPushButton(options[i].icon, options[i].text);
        button->setIconSize({40, 40});
        button->setStyleSheet("text-align: left;");
        button->setAutoDefault(false);
        QObject::connect(button, &QPushButton::clicked, &dialog, [&dialog, i]() { dialog.done(i + 1); });
        layout->addWidget(button);
    }
}

int AskChoice(QWidget* parent, const QString& title, const QString& text, const std::vector<Option>& options)
{
    Panel dialog(title, parent);
    dialog.setMinimumWidth(440);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(MakeText(text));
    if (options.size() <= 7)
        AddOptions(dialog, layout, options);
    else
    {
        QWidget* all = new QWidget;
        QVBoxLayout* allLayout = new QVBoxLayout(all);
        AddOptions(dialog, allLayout, options);
        QScrollArea* scroll = new QScrollArea;
        scroll->setWidget(all);
        scroll->setWidgetResizable(true);
        scroll->setMinimumHeight(420);
        layout->addWidget(scroll, 1);
    }
    return dialog.exec() - 1;
}

int Talk(QWidget* parent, const NPC& npc, const QString& speech, const std::vector<Option>& options)
{
    Panel dialog(ToQt(npc.GetInfo().name), parent);
    dialog.setMinimumWidth(620);

    QLabel* portrait = new QLabel;
    portrait->setPixmap(PortraitFor(npc, 190));
    QLabel* words = MakeText(speech);
    words->setMargin(12);
    words->setMinimumHeight(110);
    words->setAlignment(Qt::AlignTop);
    QWidget* parchment = new QWidget;
    parchment->setObjectName("notice");
    parchment->setAttribute(Qt::WA_StyledBackground);
    (new QVBoxLayout(parchment))->addWidget(words);

    QVBoxLayout* right = new QVBoxLayout;
    right->addWidget(MakeText(ToQt(npc.GetRole() + ", " + ToString(npc.GetRace()))));
    right->addWidget(parchment, 1);
    AddOptions(dialog, right, options);

    QHBoxLayout* layout = new QHBoxLayout(&dialog);
    layout->addWidget(portrait, 0, Qt::AlignTop);
    layout->addLayout(right, 1);
    return dialog.exec() - 1;
}

int ReadOut(QWidget* parent, const QString& title, const QString& html, const QPixmap& picture, const std::vector<Option>& options)
{
    Panel dialog(title, parent);
    dialog.setMinimumWidth(820);
    QLabel* words = new QLabel(html);
    words->setTextFormat(Qt::RichText);
    words->setWordWrap(true);
    words->setStyleSheet("font-size: 21px;");   // so everybody around the table can read it
    words->setMinimumHeight(170);

    QHBoxLayout* top = new QHBoxLayout;
    top->setSpacing(22);
    if (!picture.isNull())
    {
        QLabel* image = new QLabel;
        image->setPixmap(picture);
        top->addWidget(image, 0, Qt::AlignTop);
    }
    top->addWidget(words, 1);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->setSpacing(10);
    layout->addLayout(top, 1);
    if (options.size() > 1)
        AddOptions(dialog, layout, options);
    else
    {
        QPushButton* next = new QPushButton(options.front().text);
        next->setDefault(true);
        QObject::connect(next, &QPushButton::clicked, &dialog, [&dialog]() { dialog.done(1); });
        layout->addWidget(next, 0, Qt::AlignRight);
    }
    return dialog.exec() - 1;
}

std::optional<std::vector<int>> AskPlaces(QWidget* parent, const QString& text, const std::vector<Option>& players,
                                          const std::vector<Option>& places, const std::vector<int>& now)
{
    Panel dialog("Who goes where?", parent);
    dialog.setMinimumWidth(720);
    QGridLayout* rows = new QGridLayout;
    rows->setColumnStretch(2, 1);
    std::vector<QComboBox*> boxes;
    for (int i = 0; i < static_cast<int>(players.size()); i++)
    {
        QLabel* face = new QLabel;
        face->setPixmap(players[i].icon.pixmap(64, 64));
        QComboBox* box = new QComboBox;
        box->setIconSize({28, 28});
        for (const Option& place : places)
            box->addItem(place.icon, place.text);
        box->setCurrentIndex(now[i]);
        boxes.push_back(box);
        rows->addWidget(face, i, 0);
        rows->addWidget(MakeText(players[i].text), i, 1);
        rows->addWidget(box, i, 2);
    }
    QPushButton* go = new QPushButton("Go!");
    QPushButton* cancel = new QPushButton("Never mind");
    go->setDefault(true);
    QObject::connect(go, &QPushButton::clicked, &dialog, &QDialog::accept);
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(go);
    buttons->addWidget(cancel);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(MakeText(text));
    layout->addLayout(rows);
    layout->addLayout(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return std::nullopt;

    std::vector<int> chosen;
    for (const QComboBox* box : boxes)
        chosen.push_back(box->currentIndex());
    return chosen;
}

std::optional<SkillRoll> RollSkill(QWidget* parent, const QString& title, const QString& story, Skill skill, int needed,
                                   const std::vector<PlayerCharacter*>& characters, const Ruleset& rules, bool canCancel)
{
    Panel dialog(title, parent);
    dialog.setMinimumWidth(560);

    // Who tries it? The best one is already chosen.
    QHBoxLayout* faces = new QHBoxLayout;
    QButtonGroup group;
    int best = 0;
    for (int i = 0; i < static_cast<int>(characters.size()); i++)
    {
        const int bonus = SkillBonus(*characters[i], skill, rules);
        QToolButton* face = new QToolButton;
        face->setCheckable(true);
        face->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        face->setIconSize({84, 84});
        face->setIcon(PortraitFor(*characters[i], 84));
        face->setText(ToQt(characters[i]->GetInfo().name).section(' ', 0, 0) + " " + (bonus < 0 ? "" : "+") + QString::number(bonus));
        group.addButton(face, i);
        faces->addWidget(face);
        if (bonus > SkillBonus(*characters[best], skill, rules))
            best = i;
    }

    QCheckBox* inspiration = new QCheckBox("Use inspiration: roll two dice, the highest counts");
    auto showInspiration = [&]()
    {
        inspiration->setChecked(false);
        inspiration->setVisible(characters[group.checkedId()]->HasInspiration());
    };
    QObject::connect(&group, &QButtonGroup::idClicked, &dialog, showInspiration);
    group.button(best)->setChecked(true);

    DieView* die = new DieView;
    QLabel* result = MakeTitle(" ");
    result->setAlignment(Qt::AlignCenter);
    QPushButton* roll = new QPushButton("Roll");
    QPushButton* close = new QPushButton("Never mind");
    close->setAutoDefault(false);

    std::optional<SkillRoll> outcome;
    Check check;
    QObject::connect(roll, &QPushButton::clicked, &dialog, [&]()
    {
        PlayerCharacter& who = *characters[group.checkedId()];
        const bool lucky = inspiration->isChecked();
        if (lucky)
            who.SetInspiration(false);
        check = RollCheck(SkillBonus(who, skill, rules), needed, lucky ? Luck::ADVANTAGE : Luck::NORMAL);
        outcome = SkillRoll{&who, check.success};
        for (QAbstractButton* face : group.buttons())
            face->setEnabled(false);
        inspiration->setEnabled(false);
        roll->setEnabled(false);
        close->setVisible(false);
        die->Roll(check);
    });
    QObject::connect(die, &DieView::Landed, &dialog, [&]()
    {
        result->setText(ToQt(ToString(check)) + ": " + (check.success ? "success!" : "failure"));
        close->setText("Continue");
        close->setVisible(true);
        close->setFocus();
    });
    QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(roll);
    buttons->addWidget(close);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(MakeText(story));
    layout->addWidget(MakeText(ToQt(ToString(skill) + " (" + ToString(StatFor(skill)) + "): you need "
                                    + std::to_string(needed) + " or more. Who tries it?")));
    layout->addLayout(faces);
    layout->addWidget(inspiration);
    layout->addWidget(die);
    layout->addWidget(result);
    layout->addLayout(buttons);
    // After the layout: a widget that is shown before it lies in a dialog flashes as a window of its own
    showInspiration();
    close->setVisible(canCancel);
    dialog.exec();

    // Closing the window doesn't help against something that happens anyway
    if (!outcome && !canCancel)
        outcome = SkillRoll{characters[group.checkedId()], false};
    return outcome;
}

} // namespace cforge
