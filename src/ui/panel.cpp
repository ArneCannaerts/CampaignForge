#include "ui/panel.h"

#include <QEvent>
#include <QShowEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/uihelpers.h"

namespace cforge
{

static constexpr int EDGE = 22;
static constexpr int TITLE = 40;   // the height of the title and the line below it

// Vereiste 12: no globals, but statics if needed
// Het aantal open panelen hoort bij de klasse Panel en niet bij een object. Daarom is het een
// private static lid en geen globale variabele: enkel Panel kan het wijzigen.
int Panel::open = 0;

// SubWindow = a part of the main window, but the Tab key stays inside it
Panel::Panel(const QString& title, QWidget* parent)
    : QDialog(parent != nullptr ? parent->window() : nullptr, parent != nullptr ? Qt::SubWindow : Qt::Dialog)
{
    setWindowTitle(title);
    setMinimumWidth(QFontMetrics(TitleFont(17)).horizontalAdvance(title) + 2 * EDGE + 8);   // room for the whole title
    setContentsMargins(EDGE - 8, EDGE - 8 + (title.isEmpty() ? 0 : TITLE), EDGE - 8, EDGE - 8);   // the layout adds a few pixels
}

// Vereiste 24: at least 2 destructors
// Een Panel verduistert het scherm erachter met een eigen widget (shade) die niet zijn child is. De
// destructor sluit het paneel en verwijdert die schaduw, anders blijft het scherm donker en
// geblokkeerd.
Panel::~Panel()
{
    if (isVisible())
        hide();   // here, because after this hideEvent doesn't belong to a Panel any more
    delete shade;
}

bool Panel::IsAnyOpen()
{
    return open > 0;
}

void Panel::Fit()
{
    if (parentWidget() == nullptr)
        return;
    const QSize room = parentWidget()->size() - QSize(24, 24);
    QSize wanted = size();
    if (!hasOwnSize && layout() != nullptr)
    {
        // It only grows, because a panel that jumps while you use it is annoying
        const int width = std::max({layout()->totalSizeHint().width(), minimumWidth(), isVisible() ? size().width() : 0});
        const int height = layout()->hasHeightForWidth() ? layout()->totalHeightForWidth(width) : layout()->totalSizeHint().height();
        wanted = QSize(width, std::max({height, minimumHeight(), isVisible() ? size().height() : 0}));
    }
    wanted = wanted.boundedTo(room);
    if (minimumWidth() > room.width() || minimumHeight() > room.height())
        setMinimumSize(minimumSize().boundedTo(room));
    resize(wanted);
    move((parentWidget()->width() - width()) / 2, (parentWidget()->height() - height()) / 2);
}

bool Panel::event(QEvent* event)
{
    const bool done = QDialog::event(event);
    if (event->type() == QEvent::LayoutRequest && isVisible())
        Fit();   // something in it got bigger
    return done;
}

bool Panel::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize)
    {
        if (shade)
            shade->setGeometry(parentWidget()->rect());
        Fit();
    }
    return QDialog::eventFilter(watched, event);
}

void Panel::showEvent(QShowEvent* event)
{
    if (!event->spontaneous() && parentWidget() != nullptr)
    {
        open++;
        focusBefore = parentWidget()->focusWidget();
        shade = new QWidget(parentWidget());
        shade->setObjectName("shade");
        shade->setAttribute(Qt::WA_StyledBackground);
        shade->setGeometry(parentWidget()->rect());
        shade->show();
        shade->raise();
        parentWidget()->installEventFilter(this);
        hasOwnSize = testAttribute(Qt::WA_Resized);
        Fit();
        raise();
    }
    QDialog::showEvent(event);
    // The first field, or else the first button
    if (!event->spontaneous() && (focusWidget() == nullptr || !isAncestorOf(parentWidget() != nullptr ? parentWidget()->focusWidget() : nullptr)))
    {
        setFocus();
        focusNextChild();
    }
}

void Panel::hideEvent(QHideEvent* event)
{
    if (!event->spontaneous() && shade)
    {
        open--;
        parentWidget()->removeEventFilter(this);
        shade->hide();
        shade->deleteLater();
        shade = nullptr;
        if (focusBefore)
            focusBefore->setFocus();
    }
    QDialog::hideEvent(event);
}

void Panel::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // A page: lighter in the middle, darker at the edges
    QRadialGradient page(rect().center(), std::max(width(), height()) * 0.75);
    page.setColorAt(0, QColor("#f8ecd2"));
    page.setColorAt(0.7, QColor("#f0ddb4"));
    page.setColorAt(1, QColor("#d9bb84"));
    p.setPen(QPen(QColor("#2a180d"), 3));
    p.setBrush(page);
    p.drawRoundedRect(QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 5, 5);
    p.setPen(QPen(QColor("#b98a35"), 1.5));
    p.setBrush(Qt::NoBrush);
    const QRectF line = QRectF(rect()).adjusted(8, 8, -8, -8);
    p.drawRect(line);
    p.setBrush(QColor("#7a1f12"));   // a red diamond on every corner
    for (const QPointF& corner : {line.topLeft(), line.topRight(), line.bottomLeft(), line.bottomRight()})
        p.drawPolygon(QPolygonF({corner + QPointF(0, -5), corner + QPointF(5, 0), corner + QPointF(0, 5), corner + QPointF(-5, 0)}));

    if (windowTitle().isEmpty())
        return;
    const QRectF title(EDGE, 14, width() - 2 * EDGE, TITLE - 6);
    const QFont font = TitleFont(17);
    p.setFont(font);
    p.setPen(QColor("#7a1f12"));
    p.drawText(title, Qt::AlignVCenter, QFontMetrics(font).elidedText(windowTitle(), Qt::ElideRight, static_cast<int>(title.width())));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#b98a35"));   // gets thinner to the right, like in the rule books
    p.drawPolygon(QPolygonF({title.bottomLeft() + QPointF(0, 2), title.bottomRight() + QPointF(0, 3.4), title.bottomLeft() + QPointF(0, 5)}));
}

// ---- Short messages ----

// Returns true if the first button was clicked
static bool Ask(QWidget* parent, const QString& title, const QString& text, const QPixmap& picture, const QStringList& buttonTexts)
{
    Panel panel(title, parent);
    panel.setMinimumWidth(430);
    QLabel* words = new QLabel(text);
    words->setTextFormat(Qt::PlainText);
    words->setWordWrap(true);

    QHBoxLayout* middle = new QHBoxLayout;
    if (!picture.isNull())
    {
        QLabel* image = new QLabel;
        image->setPixmap(picture);
        middle->addWidget(image, 0, Qt::AlignTop);
    }
    middle->addWidget(words, 1);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    for (const QString& buttonText : buttonTexts)
    {
        QPushButton* button = new QPushButton(buttonText);
        QObject::connect(button, &QPushButton::clicked, &panel, buttons->count() == 1 ? &QDialog::accept : &QDialog::reject);
        button->setDefault(buttons->count() == 1);
        buttons->addWidget(button);
    }
    QVBoxLayout* layout = new QVBoxLayout(&panel);
    layout->addLayout(middle, 1);
    layout->addSpacing(8);
    layout->addLayout(buttons);
    return panel.exec() == QDialog::Accepted;
}

void ShowMessage(QWidget* parent, const QString& title, const QString& text, const QPixmap& picture)
{
    Ask(parent, title, text, picture, {"Continue"});
}

void ShowError(QWidget* parent, const QString& text)
{
    Ask(parent, "Hold on", text, QPixmap(), {"OK"});
}

bool Confirm(QWidget* parent, const QString& question)
{
    return Ask(parent, "Are you sure?", question, QPixmap(), {"Yes", "No"});
}

} // namespace cforge
