#include "Theme.h"

#include <QApplication>
#include <QPalette>
#include <vector>

namespace {

const std::vector<Theme>& themes() {
    static const std::vector<Theme> list = {
        //     name     window      card        accent      hover       soft        text        muted       border      viewBg      viewText    viewMuted   histBar
        {"Pink",  QColor("#FFF4F8"), QColor("#FFFFFF"), QColor("#C2185B"), QColor("#A3144B"), QColor("#FCE4EC"),
                  QColor("#3B2330"), QColor("#8A6677"), QColor("#F2C1D4"),
                  QColor("#2E1A25"), QColor("#FFE9F1"), QColor("#D9A9BF"), QColor("#E48AB0")},
        {"Green", QColor("#F3FAF5"), QColor("#FFFFFF"), QColor("#2E8B57"), QColor("#23754A"), QColor("#E1F3E8"),
                  QColor("#1F3328"), QColor("#5F7A6A"), QColor("#BFE0CB"),
                  QColor("#17261E"), QColor("#E9FFF1"), QColor("#A8CDB6"), QColor("#6FCF97")},
    };
    return list;
}

const Theme* g_current = nullptr;

const char* kStyleTemplate = R"CSS(
* { font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif; font-size: 10pt; }
QMainWindow, QWidget#central { background: %window%; }
QLabel { background: transparent; color: %text%; }
QLabel#title { font-size: 20pt; font-weight: bold; color: %accent%; }
QLabel#subtitle { color: %muted%; }
QLabel#desc { background: %accentSoft%; border-radius: 8px; padding: 8px 10px; }
QLabel#welcomeTitle { font-size: 22pt; font-weight: bold; color: %accent%; }
QLabel#welcomeText { font-size: 11pt; color: %muted%; }
QFrame#welcome { background: %card%; border: 2px dashed %border%; border-radius: 16px; }

QMenuBar { background: %window%; color: %text%; }
QMenuBar::item { padding: 5px 10px; border-radius: 6px; background: transparent; }
QMenuBar::item:selected { background: %accentSoft%; }
QMenu { background: %card%; border: 1px solid %border%; padding: 4px; }
QMenu::item { padding: 6px 26px; border-radius: 5px; color: %text%; }
QMenu::item:selected { background: %accentSoft%; color: %text%; }
QMenu::separator { height: 1px; background: %border%; margin: 4px 8px; }

QTabWidget::pane { border: 1px solid %border%; border-radius: 12px; background: %card%; top: -1px; }
QTabBar::tab { background: %accentSoft%; color: %text%; padding: 8px 12px; margin-right: 4px;
               border-top-left-radius: 9px; border-top-right-radius: 9px; }
QTabBar::tab:selected { background: %accent%; color: white; font-weight: bold; }
QTabBar::tab:hover:!selected { background: %border%; }

QGroupBox { background: transparent; border: 1px solid %border%; border-radius: 10px;
            margin-top: 14px; padding: 12px 8px 8px 8px; font-weight: bold; color: %accent%; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; }
QGroupBox QLabel { font-weight: normal; }

QPushButton { background: %accent%; color: white; border: none; border-radius: 9px;
              padding: 9px 14px; font-weight: bold; }
QPushButton:hover { background: %accentHover%; }
QPushButton:disabled { background: %border%; color: %muted%; }
QPushButton#secondary { background: %card%; color: %accent%; border: 2px solid %accent%; padding: 7px 14px; }
QPushButton#secondary:hover { background: %accentSoft%; }

QComboBox { background: white; color: %text%; border: 1px solid %border%;
            border-radius: 7px; padding: 3px 8px; min-height: 24px; }
QComboBox:focus { border: 1px solid %accent%; }
QComboBox:disabled { background: %window%; color: %muted%; }
QSpinBox, QDoubleSpinBox { min-height: 24px; }
QComboBox QAbstractItemView { background: white; color: %text%; border: 1px solid %border%;
                              selection-background-color: %accent%; selection-color: white; outline: 0; }

QCheckBox { spacing: 8px; color: %text%; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 5px; border: 2px solid %accent%; background: white; }
QCheckBox::indicator:checked { background: %accent%; }

QStatusBar { background: %card%; color: %muted%; }
QToolTip { background: %card%; color: %text%; border: 1px solid %accent%; padding: 4px; }
QProgressBar { border: 1px solid %border%; border-radius: 6px; background: white; text-align: center; }
QProgressBar::chunk { background: %accent%; border-radius: 5px; }
)CSS";

}  // namespace

namespace theme {

QStringList names() {
    QStringList n;
    for (const Theme& t : themes()) n << t.name;
    return n;
}

const Theme& current() {
    return g_current ? *g_current : themes().front();
}

void apply(const QString& name) {
    g_current = &themes().front();
    for (const Theme& t : themes())
        if (t.name == name) g_current = &t;
    const Theme& t = *g_current;

    QPalette pal;
    pal.setColor(QPalette::Window, t.window);
    pal.setColor(QPalette::WindowText, t.text);
    pal.setColor(QPalette::Base, Qt::white);
    pal.setColor(QPalette::AlternateBase, t.accentSoft);
    pal.setColor(QPalette::Text, t.text);
    pal.setColor(QPalette::Button, t.card);
    pal.setColor(QPalette::ButtonText, t.text);
    pal.setColor(QPalette::Highlight, t.accent);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::ToolTipBase, t.card);
    pal.setColor(QPalette::ToolTipText, t.text);
    pal.setColor(QPalette::PlaceholderText, t.muted);
    pal.setColor(QPalette::Disabled, QPalette::Text, t.muted);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, t.muted);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, t.muted);
    qApp->setPalette(pal);

    QString css = QString::fromUtf8(kStyleTemplate);
    const struct { const char* key; QColor c; } map[] = {
        {"%window%", t.window},   {"%card%", t.card},         {"%accent%", t.accent},
        {"%accentHover%", t.accentHover}, {"%accentSoft%", t.accentSoft}, {"%text%", t.text},
        {"%muted%", t.muted},     {"%border%", t.border},
    };
    for (const auto& m : map) css.replace(QString::fromLatin1(m.key), m.c.name());
    qApp->setStyleSheet(css);
}

}  // namespace theme
