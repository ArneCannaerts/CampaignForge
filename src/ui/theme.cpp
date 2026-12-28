#include "ui/theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QPalette>

namespace cforge
{

// Colors: #f3dfb5 candlelight (text on wood), #3b2212 ink (text on parchment), #ecd3a0 parchment,
// #f8ecd2 a clean page, #2a180d dark wood, #d9a441 gold, #7a1f12 the red of titles in a book
static const char* const STYLE = R"(
    /* Backgrounds: planks everywhere, the inn itself behind the menus */
    #pages { border-image: url(:/wood.png) 0 0 0 0 stretch stretch; }
    #inn { border-image: url(:/inn.png) 0 0 0 0 stretch stretch; }
    #shade { background: rgba(12, 6, 2, 150); }

    /* A panel and the tabs of the editor are pages of a book, so ink on parchment */
    cforge--Panel QLabel, cforge--Panel QCheckBox, QTabWidget QLabel { color: #3b2212; }
    cforge--Panel #heading, QTabWidget #heading { color: #7a1f12; }
    QTextBrowser { color: #3b2212; background: #f8ecd2; border: 1px solid #b98a35; border-radius: 3px; padding: 6px; }

    QPushButton {
        color: #f3dfb5; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #8a5a30, stop:1 #633c1d);
        border: 1px solid #2a180d; border-radius: 6px; padding: 6px 14px;
    }
    QPushButton:hover, QPushButton:focus { border-color: #d9a441; }
    QPushButton:hover { color: #ffffff; background: #986536; }
    QPushButton:checked { color: #3b2212; background: #e0a83e; }
    QPushButton:pressed { background: #55331a; }
    QPushButton:disabled { color: #a08a6a; background: #4a3020; }

    /* The wooden signs of the menu */
    QPushButton#sign {
        border: none; border-image: url(:/sign.png) 0 0 0 0 stretch stretch;
        font-family: "Cinzel"; font-size: 19px; font-weight: bold; min-height: 52px;
    }
    QPushButton#sign:hover, QPushButton#sign:focus { border-image: url(:/sign_hover.png) 0 0 0 0 stretch stretch; }

    /* Everything you read or fill in is parchment */
    QLineEdit, QPlainTextEdit, QListWidget {
        color: #3b2212; background: #f6e6c4; border: 1px solid #2a180d; border-radius: 4px; padding: 3px;
        selection-color: #3b2212; selection-background-color: #e0a83e;
    }
    QComboBox QAbstractItemView {
        color: #3b2212; background: #ecd3a0; selection-color: #3b2212; selection-background-color: #e0a83e;
    }
    QLineEdit:focus, QPlainTextEdit:focus, QListWidget:focus { border-color: #d9a441; }
    QListWidget::item { padding: 4px; }
    /* Dark text on gold, so the selected row can be read whichever of the two the system leaves out */
    QListWidget::item:selected { color: #3b2212; background: #e0a83e; }

    QToolButton { color: #f3dfb5; background: #5a371c; border: 2px solid #2a180d; border-radius: 8px; padding: 6px; }
    QToolButton:hover { border-color: #d9a441; }
    QToolButton:checked { color: #3b2212; background: #e0a83e; }

    QToolTip { color: #3b2212; background: #ecd3a0; border: 1px solid #2a180d; padding: 4px; }
    QMenu { color: #3b2212; background: #ecd3a0; border: 1px solid #2a180d; }
    QMenu::item { padding: 6px 18px; }
    QMenu::item:selected { background: #e0a83e; }

    QScrollArea { background: transparent; border: none; }
    QScrollArea > QWidget > QWidget { background: transparent; }
    #notice { background: #f4e3bf; border: 1px solid #2a180d; border-radius: 4px; }
    #notice QLabel { color: #3b2212; }
    #notice #heading { color: #7a1f12; }
    #face { background: transparent; border: 1px solid transparent; color: #3b2212; padding: 2px; }
    #face:hover { background: #e0c48c; border-color: #b98a35; }

    QTabWidget::pane { background: #ecd9af; border: 2px solid #2a180d; }
    QTabBar::tab { color: #f3dfb5; background: #5a371c; border: 1px solid #2a180d; padding: 7px 12px; font-family: "Cinzel"; font-size: 13px; }
    QTabBar::tab:hover { background: #7a4d28; }
    QTabBar::tab:selected { color: #7a1f12; background: #ecd9af; }
)";

void ApplyTheme(QApplication& app)
{
    app.setStyle("Fusion");   // looks the same on every computer, also when Windows is in dark mode

    for (const char* file : {"Cinzel-Bold", "CrimsonText-Regular", "CrimsonText-Italic", "CrimsonText-SemiBold"})
        QFontDatabase::addApplicationFont(":/fonts/" + QString(file) + ".ttf");
    QFont font;
    font.setFamilies({"Crimson Text", "Palatino Linotype", "Book Antiqua", "Georgia", "DejaVu Serif"});
    font.setPointSize(13);
    app.setFont(font);

    // For the parts the style sheet doesn't mention, such as dropdowns and number fields: with a style
    // sheet those would lose their arrows
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#3a2314"));
    palette.setColor(QPalette::WindowText, QColor("#f3dfb5"));
    palette.setColor(QPalette::Base, QColor("#ecd3a0"));
    palette.setColor(QPalette::Text, QColor("#3b2212"));
    palette.setColor(QPalette::PlaceholderText, QColor("#8a6a48"));
    palette.setColor(QPalette::Button, QColor("#c89a5c"));
    palette.setColor(QPalette::ButtonText, QColor("#3b2212"));
    palette.setColor(QPalette::Highlight, QColor("#e0a83e"));
    palette.setColor(QPalette::HighlightedText, QColor("#3b2212"));
    app.setPalette(palette);

    app.setStyleSheet(STYLE);
}

} // namespace cforge
