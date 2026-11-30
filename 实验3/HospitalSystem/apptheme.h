#ifndef APPTHEME_H
#define APPTHEME_H

// 全局样式表：集中定义颜色、圆角与控件状态，界面代码只负责布局与对象名。
static const char *kAppStyleSheet = R"QSS(
* {
    font-family: "Microsoft YaHei UI", "Microsoft YaHei", "Segoe UI";
    font-size: 10pt;
    color: #1f2d3d;
}
QMainWindow, QStackedWidget#rootStack {
    background: #f4f6fa;
}
#loginPage {
    background: #eaf1fb;
}
QFrame#loginCard {
    background: #ffffff;
    border: 1px solid #dbe4f0;
    border-radius: 16px;
}
QLabel#brandTitle {
    font-size: 19pt;
    font-weight: 600;
    color: #17365d;
}
QLabel#brandSub {
    font-size: 8pt;
    color: #8a99ad;
}
QLabel#welcome {
    font-size: 11pt;
    color: #44546a;
}
QLabel#hintLabel {
    color: #8a99ad;
    font-size: 9pt;
}
QLabel#devFooter {
    color: #7b8aa0;
    font-size: 9pt;
}
QLabel#dbStatusOk {
    color: #2f855a;
    font-size: 9pt;
}
QLabel#dbStatusBad {
    color: #c0392b;
    font-size: 9pt;
}
QLabel#errorLabel {
    color: #c0392b;
    background: #fdecea;
    border: 1px solid #f5c6c0;
    border-radius: 6px;
    padding: 8px 10px;
}
QLabel#dialogTitle {
    font-size: 14pt;
    font-weight: 600;
    color: #17365d;
}
QLabel#dialogSubtitle {
    color: #7b8aa0;
    font-size: 9pt;
}
QLabel#emptyHint {
    color: #7b8aa0;
    font-size: 12pt;
    background: #ffffff;
    border: 1px dashed #dbe4f0;
    border-radius: 10px;
}
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox {
    border: 1px solid #cfd9e6;
    border-radius: 6px;
    padding: 6px 9px;
    background: #ffffff;
    min-height: 18px;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus {
    border: 1px solid #2b6cb0;
}
QComboBox::drop-down, QDateEdit::drop-down {
    border: none;
    width: 22px;
}
QComboBox QAbstractItemView {
    border: 1px solid #cfd9e6;
    selection-background-color: #d6e6fb;
    selection-color: #17365d;
    background: #ffffff;
    outline: none;
}
QPushButton {
    border: 1px solid #cfd9e6;
    background: #ffffff;
    border-radius: 6px;
    padding: 7px 18px;
}
QPushButton:hover {
    background: #f0f5fc;
    border-color: #b9cbe2;
}
QPushButton:pressed {
    background: #e2ecf9;
}
QPushButton[role="primary"] {
    background: #2b6cb0;
    border: 1px solid #2b6cb0;
    color: #ffffff;
    font-weight: 600;
}
QPushButton[role="primary"]:hover {
    background: #2f7ac4;
}
QPushButton[role="primary"]:disabled {
    background: #a9bdd6;
    border-color: #a9bdd6;
}
QPushButton[role="ghost"] {
    background: transparent;
    border: 1px solid #3d5670;
    color: #d7e2ee;
}
QPushButton[role="ghost"]:hover {
    background: #26394d;
}
QFrame#sidebar {
    background: #1d2b3a;
}
QLabel#sideTitle {
    color: #ffffff;
    font-size: 13pt;
    font-weight: 600;
}
QLabel#sideSub {
    color: #8aa0b8;
    font-size: 8pt;
}
QLabel#sideDev {
    color: #9db1c7;
    font-size: 9pt;
}
QListWidget#nav {
    background: transparent;
    border: none;
    outline: none;
}
QListWidget#nav::item {
    color: #d7e2ee;
    padding: 10px 12px;
    border-radius: 8px;
    margin: 3px 8px;
}
QListWidget#nav::item:selected {
    background: #2b6cb0;
    color: #ffffff;
}
QListWidget#nav::item:hover {
    background: #26394d;
}
QFrame#headerBar {
    background: #ffffff;
    border-bottom: 1px solid #e3eaf3;
}
QLabel#pageTitle {
    font-size: 14pt;
    font-weight: 600;
    color: #17365d;
}
QLabel#pageSub {
    color: #8a99ad;
    font-size: 9pt;
}
QLabel#userLabel {
    color: #4a5a70;
}
QLabel#dbLabel {
    color: #2f855a;
}
QToolBar {
    background: transparent;
    border: none;
    spacing: 6px;
    padding: 4px 0;
}
QToolButton {
    border: 1px solid #dbe4f0;
    border-radius: 6px;
    padding: 6px 12px;
    background: #ffffff;
    color: #24405f;
}
QToolButton:hover {
    background: #eaf2fc;
    border-color: #b9cbe2;
}
QToolButton:pressed {
    background: #dbe9fa;
}
QToolButton:disabled {
    color: #a8b4c4;
    background: #f7f9fc;
}
QTableView {
    background: #ffffff;
    border: 1px solid #e1e8f2;
    border-radius: 8px;
    gridline-color: #edf1f7;
    selection-background-color: #d6e6fb;
    selection-color: #17365d;
    alternate-background-color: #f8fafd;
}
QTableView::item {
    padding: 4px 8px;
}
QHeaderView::section {
    background: #eef3fa;
    color: #35506e;
    border: none;
    border-right: 1px solid #e3eaf3;
    border-bottom: 1px solid #dbe4f0;
    padding: 8px;
    font-weight: 600;
}
QTableCornerButton::section {
    background: #eef3fa;
    border: none;
}
QPlainTextEdit#sqlEdit {
    background: #1e2a38;
    color: #e6edf3;
    border: 1px solid #16202b;
    border-radius: 8px;
    font-family: Consolas, "Microsoft YaHei UI";
    font-size: 10pt;
    padding: 8px;
}
QLabel#sqlStatus {
    color: #4a5a70;
}
QLabel#sqlStatusError {
    color: #c0392b;
}
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background: #c9d5e4;
    border-radius: 5px;
    min-height: 24px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0px;
}
QStatusBar {
    background: #ffffff;
    border-top: 1px solid #e3eaf3;
    color: #5a6b80;
}
QStatusBar::item {
    border: none;
}
QGroupBox {
    border: 1px solid #e1e8f2;
    border-radius: 8px;
    margin-top: 12px;
    background: #ffffff;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 4px;
    color: #35506e;
    font-weight: 600;
}
)QSS";

#endif // APPTHEME_H
