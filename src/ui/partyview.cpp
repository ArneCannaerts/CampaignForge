#include "ui/partyview.h"

#include <QMouseEvent>
#include <QPainter>

#include "character/playercharacter.h"
#include "mechanics/ruleset/ruleset.h"
#include "ui/icons.h"
#include "ui/portrait.h"
#include "ui/uihelpers.h"

namespace cforge
{

static constexpr int CARD = 88;   // the height of one card, with the space below it

PartyView::PartyView(QWidget* parent)
    : QWidget(parent)
{
    setCursor(Qt::PointingHandCursor);
    setMinimumWidth(270);
}

void PartyView::Show(const std::vector<Member>& newMembers, const Ruleset& newRules)
{
    members = newMembers;
    rules = &newRules;
    setFixedHeight(CARD * static_cast<int>(members.size()));
    update();
}

void PartyView::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QFont small = font();
    small.setPixelSize(13);
    QFont big = font();
    big.setPixelSize(16);
    big.setBold(true);
    const QColor ink("#3b2212");
    const QPixmap crown = StandardIcon("crown").pixmap(52, 52);   // of the game leader

    for (int i = 0; i < static_cast<int>(members.size()); i++)
    {
        const PlayerCharacter& c = *members[i].character;
        const QRectF card(1, i * CARD + 1, width() - 2, CARD - 8);
        const Member& member = members[i];
        p.setPen(member.hasTurn ? QPen(QColor("#ffcf4a"), 4) : QPen(QColor("#2a180d"), 1.5));
        p.setBrush(QColor(member.hasTurn ? "#fbeecb" : member.isDone ? "#c9ad7c" : "#ecd3a0"));
        p.drawRoundedRect(card, 8, 8);
        p.setOpacity(c.IsAlive() ? 1 : 0.4);
        p.drawPixmap(card.topLeft() + QPointF(5, 5), PortraitFor(c, 70));
        p.setOpacity(1);
        if (member.isLeader)
            p.drawPixmap(QRectF(card.left() + 3, card.top() + 3, 26, 26), crown, crown.rect());

        const double left = card.left() + 84;
        const double room = card.width() - 92;
        auto drawLine = [&](const QFont& font, double top, const QString& text)
        {
            p.setFont(font);
            p.setPen(ink);
            p.drawText(QRectF(left, card.top() + top, room, 20), Qt::AlignVCenter,
                       QFontMetrics(font).elidedText(text, Qt::ElideRight, static_cast<int>(room)));
        };
        drawLine(big, 4, ToQt(c.GetInfo().name));
        drawLine(small, 23, (members[i].player.isEmpty() ? "" : members[i].player + ", ") + "level "
                                + QString::number(c.GetLevel()) + " " + ToQt(ToString(c.GetCharacterClass())));

        const QRectF bar(left, card.top() + 44, room - 4, 13);
        const double part = c.GetMaxHealth() > 0 ? c.GetHealth() / static_cast<double>(c.GetMaxHealth()) : 0;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#6b4a2c"));
        p.drawRoundedRect(bar, 5, 5);
        p.setBrush(part > 0.5 ? QColor("#5d9440") : part > 0.25 ? QColor("#d99a2b") : QColor("#b8382a"));
        if (part > 0)
            p.drawRoundedRect(QRectF(bar.left(), bar.top(), std::max(8.0, bar.width() * part), bar.height()), 5, 5);
        QFont tiny = small;
        tiny.setPixelSize(11);
        tiny.setBold(true);
        p.setFont(tiny);
        p.setPen(Qt::white);
        p.drawText(bar, Qt::AlignCenter, QString::number(c.GetHealth()) + "/" + QString::number(c.GetMaxHealth()));
        drawLine(small, 58, "AC " + QString::number(rules->ArmorClass(c)) + (c.HasInspiration() ? ", inspired" : "") + ", " + member.place);
    }
}

void PartyView::mousePressEvent(QMouseEvent* event)
{
    const int row = static_cast<int>(event->position().y()) / CARD;
    if (row < static_cast<int>(members.size()))
        emit Clicked(row);
}

} // namespace cforge
