#include "ui/puzzledialog.h"

#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <memory>
#include <numeric>
#include <random>

#include "character/playercharacter.h"
#include "ui/icons.h"
#include "ui/panel.h"
#include "ui/storydialogs.h"
#include "ui/uihelpers.h"
#include "world/puzzle.h"

namespace cforge
{

// Every kind of puzzle makes its own field and calls this when the players tried something
using Tried = std::function<void(bool isRight)>;

static int RandomNumber(int below)
{
    static std::mt19937 generator(std::random_device{}());
    return std::uniform_int_distribution<int>(0, below - 1)(generator);
}

// A piece with the same name as a picture in assets/icons also shows that picture
static QIcon PieceIcon(const std::string& piece)
{
    const QString file = ":/icons/" + IconNameFor(ToQt(piece)) + ".png";
    return QFile::exists(file) ? QIcon(file) : QIcon();
}

static QWidget* MakeRiddle(const Puzzle& puzzle, Tried tried)
{
    QWidget* field = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(field);
    QLineEdit* answer = new QLineEdit;
    answer->setPlaceholderText("Your answer");
    QPushButton* say = new QPushButton("Say it out loud");
    say->setDefault(true);
    layout->addWidget(answer, 1);
    layout->addWidget(say);
    QObject::connect(say, &QPushButton::clicked, field, [=, &puzzle]()
    {
        if (answer->text().trimmed().isEmpty())
            return;
        const bool isRight = puzzle.IsRight({answer->text().toStdString()});
        answer->selectAll();
        answer->setFocus();
        tried(isRight);
    });
    return field;
}

static QWidget* MakeOrder(const Puzzle& puzzle, Tried tried)
{
    QWidget* field = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(field);
    QGridLayout* grid = new QGridLayout;
    QLabel* chosen = new QLabel(" ");
    chosen->setTextFormat(Qt::PlainText);
    chosen->setWordWrap(true);
    layout->addLayout(grid);
    layout->addWidget(chosen);

    auto pressed = std::make_shared<std::vector<std::string>>();
    const int count = static_cast<int>(puzzle.GetPieces().size());
    const int perRow = count <= 4 ? 2 : 3;
    for (int i = 0; i < count; i++)
    {
        const std::string piece = puzzle.GetPieces()[i];
        QPushButton* button = new QPushButton(PieceIcon(piece), ToQt(piece));
        button->setIconSize({44, 44});
        button->setAutoDefault(false);
        QObject::connect(button, &QPushButton::clicked, field, [=, &puzzle]()
        {
            pressed->push_back(piece);
            QStringList names;
            for (const std::string& p : *pressed)
                names.append(ToQt(p));
            chosen->setText(names.join(", then "));
            if (pressed->size() < puzzle.GetAnswers().size())
                return;
            const bool isRight = puzzle.IsRight(*pressed);
            pressed->clear();
            tried(isRight);
        });
        grid->addWidget(button, i / perRow, i % perRow);
    }
    return field;
}

static QWidget* MakeLock(const Puzzle& puzzle, Tried tried)
{
    QWidget* field = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(field);
    QHBoxLayout* rings = new QHBoxLayout;
    layout->addLayout(rings);
    auto turned = std::make_shared<std::vector<std::string>>(puzzle.GetAnswers().size(), puzzle.GetPieces().front());
    for (std::size_t ring = 0; ring < turned->size(); ring++)
    {
        QToolButton* up = new QToolButton;
        QToolButton* down = new QToolButton;
        up->setArrowType(Qt::UpArrow);
        down->setArrowType(Qt::DownArrow);
        QLabel* picture = new QLabel;
        QLabel* name = new QLabel;
        picture->setFixedHeight(68);
        QVBoxLayout* column = new QVBoxLayout;
        for (QWidget* part : std::initializer_list<QWidget*>{up, picture, name, down})
            column->addWidget(part, 0, Qt::AlignHCenter);
        rings->addLayout(column);

        auto turn = [=, &puzzle](int step)
        {
            const std::vector<std::string>& pieces = puzzle.GetPieces();
            const int count = static_cast<int>(pieces.size());
            const int now = static_cast<int>(std::find(pieces.begin(), pieces.end(), (*turned)[ring]) - pieces.begin());
            const std::string& next = pieces[(now + step + count) % count];
            (*turned)[ring] = next;
            picture->setPixmap(PieceIcon(next).pixmap(64, 64));
            name->setText(ToQt(next));
        };
        turn(0);
        QObject::connect(up, &QToolButton::clicked, field, [turn]() { turn(1); });
        QObject::connect(down, &QToolButton::clicked, field, [turn]() { turn(-1); });
    }
    QPushButton* open = new QPushButton("Try the lock");
    open->setAutoDefault(false);
    layout->addWidget(open, 0, Qt::AlignHCenter);
    QObject::connect(open, &QPushButton::clicked, field, [=, &puzzle]() { tried(puzzle.IsRight(*turned)); });
    return field;
}

static QWidget* MakeLights(const Puzzle& puzzle, Tried tried)
{
    QWidget* field = new QWidget;
    QGridLayout* grid = new QGridLayout(field);
    grid->setAlignment(Qt::AlignCenter);
    const int size = puzzle.GetSize();
    auto burns = std::make_shared<std::vector<bool>>(size * size, true);
    auto touch = [=](int light)
    {
        const int row = light / size;
        const int column = light % size;
        const int around[5][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        for (const auto& [down, right] : around)
        {
            if (row + down >= 0 && row + down < size && column + right >= 0 && column + right < size)
            {
                const int next = (row + down) * size + column + right;
                (*burns)[next] = !(*burns)[next];
            }
        }
    };
    auto isDone = [=]() { return std::all_of(burns->begin(), burns->end(), [](bool b) { return b; }); };
    // Starts solved and gets touched at random, so there is always a way back
    while (isDone())
    {
        for (int i = 0; i < size * 2; i++)
            touch(RandomNumber(size * size));
    }

    auto lights = std::make_shared<std::vector<QToolButton*>>();
    auto show = [=]()
    {
        for (int i = 0; i < size * size; i++)
        {
            (*lights)[i]->setStyleSheet((*burns)[i] ? "background: qradialgradient(cx:0.5, cy:0.5, radius:0.6, fx:0.5, fy:0.5, stop:0 #fff6c0, stop:0.5 #ffb52e, stop:1 #7a3a10); border: 3px solid #d9a441; border-radius: 30px;"
                                                    : "background: #2a2422; border: 3px solid #5a4632; border-radius: 30px;");
            (*lights)[i]->setAccessibleName((*burns)[i] ? "Burning" : "Out");
        }
    };
    for (int i = 0; i < size * size; i++)
    {
        QToolButton* light = new QToolButton;
        light->setFixedSize(60, 60);
        lights->push_back(light);
        grid->addWidget(light, i / size, i % size);
        QObject::connect(light, &QToolButton::clicked, field, [=]()
        {
            touch(i);
            show();
            if (isDone())
                tried(true);
        });
    }
    show();
    return field;
}

static QWidget* MakeMosaic(const Puzzle& puzzle, Tried tried)
{
    QWidget* field = new QWidget;
    QGridLayout* grid = new QGridLayout(field);
    grid->setAlignment(Qt::AlignCenter);
    grid->setSpacing(2);
    QPixmap picture(PicturePath(puzzle.GetPicture()));
    if (picture.isNull())
        picture = QPixmap(":/map.png");   // the file is gone, but the players have to be able to go on
    picture = picture.scaled(560, 360, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    const int size = puzzle.GetSize();
    const QSize tile(picture.width() / size, picture.height() / size);

    auto tiles = std::make_shared<std::vector<int>>(size * size);   // which part of the picture lies where
    std::iota(tiles->begin(), tiles->end(), 0);
    while (std::is_sorted(tiles->begin(), tiles->end()))
    {
        for (int i = size * size - 1; i > 0; i--)
            std::swap((*tiles)[i], (*tiles)[RandomNumber(i + 1)]);
    }

    auto buttons = std::make_shared<std::vector<QToolButton*>>();
    auto picked = std::make_shared<int>(-1);
    auto show = [=]()
    {
        for (int i = 0; i < size * size; i++)
        {
            const int part = (*tiles)[i];
            (*buttons)[i]->setIcon(picture.copy(part % size * tile.width(), part / size * tile.height(), tile.width(), tile.height()));
            (*buttons)[i]->setStyleSheet(i == *picked ? "border: 3px solid #ffcf4a; padding: 0;" : "border: 1px solid #3b2413; padding: 0;");
        }
    };
    for (int i = 0; i < size * size; i++)
    {
        QToolButton* button = new QToolButton;
        button->setIconSize(tile);
        button->setFixedSize(tile + QSize(6, 6));
        buttons->push_back(button);
        grid->addWidget(button, i / size, i % size);
        QObject::connect(button, &QToolButton::clicked, field, [=]()
        {
            if (*picked < 0)
                *picked = i;
            else
            {
                std::swap((*tiles)[*picked], (*tiles)[i]);
                *picked = -1;
            }
            show();
            if (std::is_sorted(tiles->begin(), tiles->end()))
                tried(true);
        });
    }
    show();
    return field;
}

PuzzleResult PlayPuzzle(QWidget* parent, const Puzzle& puzzle, const std::vector<PlayerCharacter*>& characters, const Ruleset& rules)
{
    PuzzleResult result;
    Panel dialog("A puzzle", parent);
    dialog.setMinimumWidth(620);
    QLabel* story = new QLabel(ToQt(puzzle.GetStory()));
    story->setTextFormat(Qt::PlainText);
    story->setWordWrap(true);
    QLabel* message = new QLabel(" ");
    message->setTextFormat(Qt::PlainText);
    message->setWordWrap(true);

    auto tried = [&](bool isRight)
    {
        if (isRight)
        {
            result.isSolved = true;
            dialog.accept();
            return;
        }
        result.mistakes++;
        message->setText("That is not it. You tried " + QString::number(result.mistakes) + (result.mistakes == 1 ? " time." : " times."));
    };
    QWidget* field = nullptr;
    QString help;
    switch (puzzle.GetKind())
    {
    case PuzzleKind::RIDDLE:
        field = MakeRiddle(puzzle, tried);
        break;
    case PuzzleKind::ORDER:
        field = MakeOrder(puzzle, tried);
        help = "Choose " + QString::number(puzzle.GetAnswers().size()) + ", in the right order.";
        break;
    case PuzzleKind::LOCK:
        field = MakeLock(puzzle, tried);
        help = "Turn every ring to the right symbol.";
        break;
    case PuzzleKind::LIGHTS:
        field = MakeLights(puzzle, tried);
        help = "Touch a light to switch it, but the ones next to it switch too. Light them all.";
        break;
    case PuzzleKind::MOSAIC:
        field = MakeMosaic(puzzle, tried);
        help = "Click on two tiles to swap them, until the picture is whole.";
        break;
    }

    std::vector<PlayerCharacter*> fresh = characters;   // who didn't look closer yet
    QPushButton* look = new QPushButton(StandardIcon("map"), "Look closer (Investigation)");
    look->setAutoDefault(false);
    QObject::connect(look, &QPushButton::clicked, &dialog, [&]()
    {
        const std::optional<SkillRoll> roll = RollSkill(&dialog, "Look closer", "There must be something that you missed.", Skill::INVESTIGATION, 12, fresh, rules, true);
        if (!roll)
            return;
        fresh.erase(std::find(fresh.begin(), fresh.end(), roll->who));
        if (roll->success)
            message->setText("Hint: " + ToQt(puzzle.GetHint()));
        else
            message->setText(ToQt(roll->who->GetInfo().name) + " sees nothing special." + (fresh.empty() ? " Rest, talk to people, or think harder." : " Maybe somebody else?"));
        look->setEnabled(!roll->success && !fresh.empty());
    });
    QPushButton* leave = new QPushButton("Leave it for now");
    leave->setAutoDefault(false);
    QObject::connect(leave, &QPushButton::clicked, &dialog, &QDialog::reject);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(story);
    if (!help.isEmpty())
    {
        QLabel* rule = new QLabel("<i>" + help + "</i>");
        rule->setWordWrap(true);
        layout->addWidget(rule);
    }
    layout->addWidget(field, 1);
    layout->addWidget(message);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(look);
    buttons->addStretch();
    buttons->addWidget(leave);
    layout->addLayout(buttons);
    look->setVisible(!puzzle.GetHint().empty());   // only now, a widget without a parent would be a window
    dialog.exec();
    return result;
}

} // namespace cforge
