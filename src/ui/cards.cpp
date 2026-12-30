#include "ui/cards.h"

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "character/enemygroup.h"
#include "character/npc.h"
#include "combat/ability.h"
#include "inventory/weapon.h"
#include "mechanics/ruleset/ruleset.h"
#include "ui/icons.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"
#include "world/poi.h"

namespace cforge
{

// What the user typed, safe to put between html
static QString Text(const std::string& text)
{
    return ToQt(text).toHtmlEscaped().replace('\n', "<br>");
}

static QString Fact(const QString& name, const QString& value)
{
    return "<div><span style='color:#7a1f12; font-weight:600'>" + name + "</span> " + value + "</div>";
}

QString CardTitle(const QString& text)
{
    return "<div style='font-family:Cinzel; font-size:21px; font-weight:bold; color:#7a1f12'>" + text + "</div>";
}

QString CardLine()
{
    return "<table width='100%' cellspacing='0' cellpadding='0' style='margin-top:5px; margin-bottom:5px'>"
           "<tr><td bgcolor='#7a1f12' style='font-size:2px'>&nbsp;</td></tr></table>";
}

static QString Heading(const QString& text)
{
    return "<div style='font-family:Cinzel; font-size:15px; font-weight:bold; color:#7a1f12; margin-top:9px'>" + text + "</div>" + CardLine();
}

static QString Bonus(int number)
{
    return (number >= 0 ? "+" : "") + QString::number(number);
}

QString StatBoxes(const Character& character, const Ruleset& rules)
{
    QString html = "<table width='100%' cellspacing='4'><tr>";
    for (int i = 0; i < static_cast<int>(StatType::COUNT); i++)
    {
        const StatType stat = static_cast<StatType>(i);
        const int score = character.GetStat(stat);
        html += "<td align='center' width='16%' bgcolor='#f8ecd2' style='border:1px solid #b98a35; padding:4px'>"
                "<span style='color:#7a1f12; font-weight:600'>" + ToQt(ToString(stat)).left(3).toUpper() + "</span><br>"
                "<span style='font-family:Cinzel; font-size:22px; color:#3b2212'>" + Bonus(rules.StatModifier(score)) + "</span><br>"
                + QString::number(score) + "</td>";
    }
    return html + "</tr></table>";
}

Card CharacterCard(const Character& c, const Campaign& campaign)
{
    const Ruleset& rules = campaign.GetRuleset();
    const Enemy* enemy = c.IsEnemy() ? static_cast<const Enemy*>(&c) : nullptr;
    const NPC* npc = c.IsEnemy() ? nullptr : static_cast<const NPC*>(&c);

    QString html = CardTitle(Text(c.GetInfo().name)) + "<div><i>"
                   + (enemy != nullptr ? QString("Enemy") : ToQt(ToString(c.GetRace()) + " " + ToString(c.GetCharacterClass())));   // a wolf is no human rogue
    if (npc != nullptr)
        html += ", " + Text(npc->GetRole()) + ", " + ToQt(ToString(npc->GetAttitude())).toLower();
    html += "</i></div>" + CardLine();
    html += Fact("Armor Class", QString::number(rules.ArmorClass(c)));
    html += Fact("Hit Points", QString::number(c.GetMaxHealth()));
    if (enemy != nullptr)
        html += Fact("Challenge", QString::number(enemy->GetChallangeRating()) + " (" + QString::number(enemy->GetXpReward(rules)) + " XP)");
    html += CardLine() + StatBoxes(c, rules);

    if (npc != nullptr)
    {
        if (!npc->GetGreeting().empty())
            html += "<p><i>\"" + Text(npc->GetGreeting()) + "\"</i></p>";
        if (!npc->GetQuests().empty())
            html += Heading("Quests");
        for (const Quest* q : npc->GetQuests())
            html += "<div>" + Text(q->GetTitle()) + "</div>";
        return {PortraitFor(c, 120), html};
    }

    html += Heading("Actions");
    for (ItemID id : c.GetLoadout().GetWeapons())
    {
        const Weapon& weapon = static_cast<const Weapon&>(*c.GetInventory().GetItem(id));
        html += "<div><b><i>" + Text(weapon.GetName()) + ".</i></b> " + Bonus(rules.AttackBonus(c, weapon)) + " to hit, "
                + ToQt(weapon.GetDamage().ToString()) + " " + ToQt(ToString(weapon.GetDamageType())).toLower() + " damage.</div>";
    }
    if (enemy->GetChallangeRating() >= 1)   // the same rule as in Encounter
    {
        for (const Ability& a : rules.Abilities(c.GetCharacterClass(), c.GetLevel()))
            html += "<div><b><i>" + ToQt(a.name) + ".</i></b> " + ToQt(a.description) + "</div>";
    }
    if (!enemy->GetDrops().GetDrops().empty())
        html += Heading("Treasure");
    for (const ItemDrop& drop : enemy->GetDrops().GetDrops())
        html += "<div>" + Text(campaign.GetItem(drop.item)->GetName()) + ", " + QString::number(drop.chance) + "%</div>";
    return {PortraitFor(c, 120), html};
}

Card ItemCard(const Item& item)
{
    QString html = CardTitle(Text(item.GetName())) + "<div><i>" + ToQt(ToString(item.GetType())) + "</i></div>" + CardLine();
    html += Fact("Weight", QString::number(item.GetWeight()) + " pounds") + Fact("Value", QString::number(item.GetValue()) + " gold");
    html += "<p>" + Text(item.GetSummary()) + "</p>";
    return {IconFor(item).pixmap(96, 96), html};
}

Card QuestCard(const Quest& quest, const Campaign& campaign)
{
    QString html = CardTitle(Text(quest.GetTitle())) + "<div><i>" + (&quest == campaign.GetMainQuest() ? "Main quest" : "Side quest") + "</i></div>"
                   + CardLine() + "<p>" + Text(quest.GetDescription()) + "</p>";
    html += Fact("Goal", ToQt(ToString(quest.GetGoal())));
    if (quest.GetTargetGroup() != nullptr)
        html += Fact("Who", Text(quest.GetTargetGroup()->GetName()));
    for (const Character* target : quest.GetTargets())
        html += Fact("Who", Text(target->GetInfo().name));
    if (quest.GetGoal() == QuestGoal::OBTAIN_ITEM && campaign.GetItem(quest.GetItem()) != nullptr)
        html += Fact("What", Text(campaign.GetItem(quest.GetItem())->GetName()));
    if (quest.GetPlace() != nullptr)
        html += Fact("Where", Text(quest.GetPlace()->GetName()));
    for (const std::unique_ptr<Character>& c : campaign.GetCharacters())
    {
        if (c->IsEnemy() || c->EarnsXp())
            continue;
        for (const Quest* given : static_cast<const NPC&>(*c).GetQuests())
        {
            if (given == &quest)
                html += Fact("Given by", Text(c->GetInfo().name));
        }
    }
    return {StandardIcon(&quest == campaign.GetMainQuest() ? "crown" : "letter").pixmap(96, 96), html};
}

} // namespace cforge
