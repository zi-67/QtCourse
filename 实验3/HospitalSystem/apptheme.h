#ifndef APPTHEME_H
#define APPTHEME_H

// 简洁版样式表：白底、细边框、单一蓝色强调，不使用阴影、渐变和自定义图标。
static const char *kAppStyleSheet = R"QSS(
* {
    font-family: "Microsoft YaHei UI", "Microsoft YaHei", "Segoe UI";
    font-size: 10pt;
    color: #202020;
}
QMainWindow, QStackedWidget#rootStack, #loginPage, #shellPage {
    background: #ffffff;
}
QFrame#loginCard {
    background: #ffffff;
    border: 1px solid #dcdcdc;
}
QLabel#brandTitle {
    font-size: 17pt;
    font-weight: 600;
}
QLabel#brandSub, QLabel#hintLabel, QLabel#devFooter, QLabel#pageSub,
QLabel#sideSub, QLabel#sideDev, QLabel#dialogSubtitle {
    color: #808080;
    font-size: 9pt;
}
QLabel#welcome {
    color: #404040;
}
QLabel#dbStatusOk, QLabel#dbLabel {
    color: #2f7d32;
    font-size: 9pt;
}
QLabel#dbStatusBad {
    color: #c62828;
    font-size: 9pt;
}
QLabel#errorLabel {
    color: #c62828;
    border: 1px solid #e0a0a0;
    background: #fdf3f3;
    padding: 6px 8px;
}
QLabel#dialogTitle {
    font-size: 13pt;
    font-weight: 600;
}
QLabel#emptyHint {
    color: #808080;
    border: 1px solid #e0e0e0;
    background: #fafafa;
}
QLabel#pageTitle {
    font-size: 13pt;
    font-weight: 600;
}
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox, QPlainTextEdit {
    border: 1px solid #c8c8c8;
    border-radius: 2px;
    padding: 5px 7px;
    background: #ffffff;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus,
QDoubleSpinBox:focus, QPlainTextEdit:focus {
    border: 1px solid #2b6cb0;
}
QPushButton, QToolButton {
    border: 1px solid #c8c8c8;
    border-radius: 2px;
    background: #f6f6f6;
    padding: 6px 14px;
}
QPushButton:hover, QToolButton:hover {
    background: #ededed;
}
QPushButton:pressed, QToolButton:pressed {
    background: #e0e0e0;
}
QPushButton:disabled, QToolButton:disabled {
    color: #a0a0a0;
    background: #f7f7f7;
}
QPushButton[role="primary"] {
    background: #2b6cb0;
    border: 1px solid #2b6cb0;
    color: #ffffff;
}
QPushButton[role="primary"]:hover {
    background: #2f7ac4;
}
QPushButton[role="primary"]:disabled {
    background: #b6c6d8;
    border-color: #b6c6d8;
    color: #ffffff;
}
QPushButton[role="ghost"] {
    background: #ffffff;
    color: #202020;
}
QFrame#sidebar {
    background: #f7f7f7;
    border-right: 1px solid #e0e0e0;
}
QLabel#sideTitle {
    font-size: 12pt;
    font-weight: 600;
}
QListWidget#nav {
    background: transparent;
    border: none;
    outline: none;
}
QListWidget#nav::item {
    padding: 8px 10px;
}
QListWidget#nav::item:selected {
    background: #dce8f6;
    color: #1a3f66;
}
QListWidget#nav::item:hover {
    background: #ececec;
}
QFrame#headerBar {
    background: #ffffff;
    border-bottom: 1px solid #e0e0e0;
}
QToolBar {
    background: transparent;
    border: none;
    spacing: 6px;
    padding: 4px 0;
}
QTableView {
    background: #ffffff;
    border: 1px solid #dcdcdc;
    gridline-color: #e8e8e8;
    selection-background-color: #dce8f6;
    selection-color: #202020;
    alternate-background-color: #fafafa;
}
QHeaderView::section {
    background: #f2f2f2;
    border: none;
    border-right: 1px solid #e0e0e0;
    border-bottom: 1px solid #d0d0d0;
    padding: 6px;
}
QTableCornerButton::section {
    background: #f2f2f2;
    border: none;
}
QLabel#sqlStatusError {
    color: #c62828;
}
QStatusBar {
    background: #fafafa;
    border-top: 1px solid #e0e0e0;
    color: #505050;
}
QStatusBar::item {
    border: none;
}
QGroupBox {
    border: 1px solid #dcdcdc;
    margin-top: 10px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 10px;
    padding: 0 4px;
}
)QSS";

#endif // APPTHEME_H
