#pragma once
#include <QColor>
#include <QString>
#include <QStringList>

// Colour scheme of the whole app. Two ready-made themes: "Pink" and "Green".
// To change a colour, edit it in Theme.cpp.
struct Theme {
    QString name;
    QColor window;       // page background
    QColor card;         // panels, menus
    QColor accent;       // buttons, selected tab, titles
    QColor accentHover;
    QColor accentSoft;   // light tint of the accent
    QColor text;
    QColor muted;        // secondary text
    QColor border;
    QColor viewBg;       // background behind images and the histogram
    QColor viewText;
    QColor viewMuted;
    QColor histBar;
};

namespace theme {
QStringList names();
const Theme& current();
void apply(const QString& name);  // sets palette + style sheet for the whole application
}  // namespace theme
