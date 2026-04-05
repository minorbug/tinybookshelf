#include "Theme.h"

QString Theme::globalStylesheet()
{
    return QStringLiteral(R"(
        QMainWindow, QWidget {
            background-color: %1;
            color: %4;
            font-size: 11px;
        }

        QToolBar {
            background-color: %2;
            border: none;
            border-bottom: 1px solid %3;
            spacing: 8px;
            padding: 6px 8px;
        }

        QToolBar QToolButton {
            color: %4;
            background: transparent;
            border: none;
            padding: 4px 8px;
            border-radius: 2px;
        }

        QToolBar QToolButton:hover {
            background-color: %3;
        }

        QComboBox {
            background-color: %2;
            color: %4;
            border: 1px solid %3;
            border-radius: 4px;
            padding: 6px 12px;
            min-height: 32px;
            font-size: 14px;
        }

        QComboBox::drop-down {
            border: none;
            width: 24px;
        }

        QComboBox QAbstractItemView {
            background-color: %2;
            color: %4;
            selection-background-color: %3;
            border: none;
            padding: 8px;
            outline: none;
            font-size: 32px;
        }

        QComboBox QAbstractItemView::item {
            padding: 16px 16px;
            min-height: 48px;
        }

        QComboBox QAbstractItemView::item:hover {
            background-color: %3;
        }

        QLineEdit {
            background-color: %2;
            color: %4;
            border: 1px solid %5;
            border-radius: 2px;
            padding: 2px 8px;
            min-height: 22px;
            selection-background-color: %6;
        }

        QListView {
            background-color: %1;
            border: none;
            outline: none;
        }

        QListView::item:hover {
            background-color: %3;
        }

        QListView::item:selected {
            background-color: %3;
            border-left: 2px solid %6;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 6px;
            margin: 0;
        }

        QScrollBar::handle:vertical {
            background: %5;
            border-radius: 3px;
            min-height: 20px;
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }

        QScrollBar:horizontal {
            height: 0;
        }

        QPushButton {
            background-color: %2;
            color: %4;
            border: 1px solid %5;
            border-radius: 2px;
            padding: 4px 12px;
            min-height: 24px;
        }

        QPushButton:hover {
            background-color: %3;
        }

        QPushButton[accent="true"] {
            background-color: %6;
            color: %1;
            border: none;
            font-weight: bold;
        }

        QPushButton[accent="true"]:hover {
            background-color: #d4952e;
        }

        QSlider::groove:horizontal {
            background: %5;
            height: 4px;
            border-radius: 2px;
        }

        QSlider::handle:horizontal {
            background: %6;
            width: 10px;
            height: 10px;
            margin: -3px 0;
            border-radius: 5px;
        }

        QSlider::sub-page:horizontal {
            background: %6;
            border-radius: 2px;
        }

        QDialog {
            background-color: %1;
            color: %4;
        }

        QLabel {
            color: %4;
        }

        QLabel[secondary="true"] {
            color: %5;
        }
    )")
    .arg(Base)       // %1
    .arg(Surface)    // %2
    .arg(SurfaceHover) // %3
    .arg(TextPrimary)  // %4
    .arg(TextSecondary) // %5
    .arg(Accent);    // %6
}
