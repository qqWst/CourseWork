#include "theme.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>
#include <QString>

using namespace std;

namespace {

const char *const kWindow = "#f3faf5";
const char *const kPanel = "#e7f3ea";
const char *const kBorder = "#a9cdb8";
const char *const kText = "#17352a";
const char *const kMuted = "#4d6b5c";
const char *const kAccent = "#357c55";
const char *const kAccentHover = "#2c6d4b";

}

void Theme::apply(QApplication &app)
{

    QApplication::setStyle(QStyleFactory::create("Fusion"));

    QFont font = app.font();
    font.setPointSize(10);
    app.setFont(font);

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(kWindow));
    palette.setColor(QPalette::WindowText, QColor(kText));
    palette.setColor(QPalette::Base, QColor("#ffffff"));
    palette.setColor(QPalette::AlternateBase, QColor(kPanel));
    palette.setColor(QPalette::Text, QColor(kText));
    palette.setColor(QPalette::Button, QColor(kAccent));
    palette.setColor(QPalette::ButtonText, QColor("#ffffff"));
    palette.setColor(QPalette::Highlight, QColor(kAccent));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    palette.setColor(QPalette::ToolTipBase, QColor("#fdf6d8"));
    palette.setColor(QPalette::ToolTipText, QColor(kText));
    palette.setColor(QPalette::Link, QColor("#1f6f8b"));
    palette.setColor(QPalette::PlaceholderText, QColor("#7c9487"));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#8aa295"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#8aa295"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#e8f2eb"));
    app.setPalette(palette);

    QString style;
    style +=

        "QWidget { font-size: 10pt; color: " + QString(kText) + "; }"
        "QDialog, QMessageBox, QMenu, QMenuBar, QStatusBar, QToolTip {"
        "  background: " + QString(kWindow) + "; color: " + QString(kText) + "; }"
        "QMenu::item { padding: 6px 22px; }"
        "QMenu::item:selected { background: " + QString(kAccent) + "; color: white; }"
        "QMenuBar::item:selected { background: " + QString(kPanel) + "; }"

        "QListWidget#navigation { background: " + QString(kPanel) + ";"
        "  border: none; padding: 8px; }"
        "QListWidget#navigation::item { padding: 10px; border-radius: 6px; }"
        "QListWidget#navigation::item:hover { background: #d3e8db; }"
        "QListWidget#navigation::item:selected {"
        "  background: " + QString(kAccent) + "; color: white; font-weight: bold; }"

        "QListWidget { background: #ffffff; border: 1px solid " + QString(kBorder) + ";"
        "  border-radius: 6px; padding: 4px; }"
        "QListWidget::item { color: " + QString(kText) + "; padding: 8px; border-radius: 6px; }"
        "QListWidget::item:hover { background: " + QString(kPanel) + "; }"
        "QListWidget::item:selected { background: " + QString(kAccent) + "; color: white; }"

        "QLabel#title { font-size: 22pt; font-weight: bold; color: #1d5c40; }"
        "QLabel#subtitle { font-size: 14pt; font-weight: bold; color: #23654a; }"
        "QLabel#hint { color: " + QString(kMuted) + "; }"

        "QPushButton { background: " + QString(kAccent) + "; color: white;"
        "  font-weight: bold; border: none; border-radius: 6px; padding: 7px 14px; }"
        "QPushButton:hover { background: " + QString(kAccentHover) + "; }"
        "QPushButton:pressed { background: #2a6444; }"
        "QPushButton:disabled { background: #c9dcd2; color: #44604f; }"

        "QLineEdit, QComboBox, QSpinBox { background: #ffffff; color: " + QString(kText) + ";"
        "  border: 1px solid " + QString(kBorder) + "; border-radius: 5px; padding: 5px;"
        "  selection-background-color: " + QString(kAccent) + "; selection-color: white; }"
        "QLineEdit:focus, QComboBox:focus { border: 1px solid " + QString(kAccent) + "; }"
        "QComboBox QAbstractItemView { background: #ffffff; color: " + QString(kText) + ";"
        "  selection-background-color: " + QString(kAccent) + "; selection-color: white; }"

        "QTableWidget { background: #ffffff; alternate-background-color: " + QString(kPanel) + ";"
        "  gridline-color: #cadfd3; border: 1px solid " + QString(kBorder) + ";"
        "  border-radius: 6px; }"
        "QTableWidget::item { color: " + QString(kText) + "; padding: 4px; }"
        "QTableWidget::item:selected { background: " + QString(kAccent) + "; color: white; }"
        "QHeaderView::section { background: " + QString(kPanel) + "; color: #1d5c40;"
        "  padding: 6px; border: none; border-bottom: 1px solid " + QString(kBorder) + "; }"

        "QTextBrowser, QTextEdit { background: #ffffff; color: " + QString(kText) + ";"
        "  border: 1px solid " + QString(kBorder) + "; border-radius: 6px; }"

        "QGroupBox { border: 1px solid " + QString(kBorder) + "; border-radius: 6px;"
        "  margin-top: 12px; padding: 10px 8px 8px 8px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px;"
        "  color: #23654a; font-weight: bold; }"

        "QCheckBox { color: " + QString(kText) + "; spacing: 8px; }"
        "QCheckBox::indicator { width: 16px; height: 16px; border-radius: 3px;"
        "  border: 1px solid " + QString(kBorder) + "; background: #ffffff; }"
        "QCheckBox::indicator:checked { background: " + QString(kAccent) + ";"
        "  border: 1px solid " + QString(kAccent) + "; }"
        "QScrollBar:vertical, QScrollBar:horizontal { background: " + QString(kPanel) + ";"
        "  border: none; width: 12px; height: 12px; margin: 0; }"
        "QScrollBar::handle { background: #b6d3c2; border-radius: 6px; }"
        "QScrollBar::handle:hover { background: #95bda7; }"
        "QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }";

    app.setStyleSheet(style);
}
