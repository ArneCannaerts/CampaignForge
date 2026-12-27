#include "ui/theme.h"

#include <QApplication>
#include <QFont>
#include <QPalette>

// Colors: #f3dfb5 candlelight (text on wood), #3b2212 ink (text on parchment), #ecd3a0 parchment,
// #2a180d dark wood, #d9a441 gold
static const char* const STYLE = R"(
    /* Backgrounds: planks everywhere, the inn itself behind the menus */
    #pages { border-image: url(:/wood.png) 0 0 0 0 stretch stretch; }
    #inn { border-image: url(:/inn.png) 0 0 0 0 stretch stretch; }
    QDialog { background: #3a2314; }

    QPushButton {
        color: #f3dfb5; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #8a5a30, stop:1 #633c1d);
        border: 1px solid #2a180d; border-radius: 6px; padding: 6px 14px;
    }
    QPushButton:hover, QPushButton:focus { border-color: #d9a441; }
    QPushButton:hover { color: #ffffff; background: #986536; }
    QPushButton:pressed { background: #55331a; }
    QPushButton:disabled { color: #a08a6a; background: #4a3020; }

    /* The wooden signs of the menu */
    QPushButton#sign {
        border: none; border-image: url(:/sign.png) 0 0 0 0 stretch stretch;
        font-size: 19px; font-weight: bold; min-height: 52px;
    }
    QPushButton#sign:hover, QPushButton#sign:focus { border-image: url(:/sign_hover.png) 0 0 0 0 stretch stretch; }

    /* Everything you read or fill in is parchment */
    QLineEdit, QPlainTextEdit, QListWidget {
        color: #3b2212; background: #ecd3a0; border: 1px solid #2a180d; border-radius: 4px; padding: 3px;
        selection-color: #fff3d6; selection-background-color: #8a4a1f;
    }
    QLineEdit:focus, QPlainTextEdit:focus, QListWidget:focus { border-color: #d9a441; }
    QListWidget::item { padding: 4px; }
    QListWidget::item:selected { color: #fff3d6; background: #8a4a1f; }

    QScrollArea { background: transparent; border: none; }
    QScrollArea > QWidget > QWidget { background: transparent; }
    #notice { background: #ecd3a0; border: 1px solid #2a180d; border-radius: 4px; }
    #notice QLabel { color: #3b2212; }

    QTabWidget::pane { background: rgba(30, 16, 8, 150); border: 1px solid #2a180d; }
    QTabBar::tab { color: #f3dfb5; background: #5a371c; border: 1px solid #2a180d; padding: 7px 12px; }
    QTabBar::tab:hover { background: #7a4d28; }
    QTabBar::tab:selected { color: #3b2212; background: #ecd3a0; }
)";

void ApplyTheme(QApplication& app)
{
    app.setStyle("Fusion");   // looks the same on every computer, also when Windows is in dark mode

    QFont font;
    font.setFamilies({"Palatino Linotype", "Book Antiqua", "Georgia", "DejaVu Serif"});
    font.setPointSize(11);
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
    palette.setColor(QPalette::Highlight, QColor("#8a4a1f"));
    palette.setColor(QPalette::HighlightedText, QColor("#fff3d6"));
    app.setPalette(palette);

    app.setStyleSheet(STYLE);
}
