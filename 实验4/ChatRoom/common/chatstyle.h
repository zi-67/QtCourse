#ifndef CHATSTYLE_H
#define CHATSTYLE_H

// 与实验3保持一致的极简风格：白底、细边框、唯一强调色。

static const char *kChatStyle = R"QSS(
* {
    font-family: "Microsoft YaHei UI", "Microsoft YaHei", "Segoe UI";
    font-size: 10pt;
    color: #202020;
}
QMainWindow, QWidget#page, QStackedWidget#loginStack {
    background: #ffffff;
}
QFrame#loginCard {
    background: #ffffff;
    border: 1px solid #dcdcdc;
}
QLabel#title {
    font-size: 14pt;
    font-weight: 600;
}
QLabel#cardTitle {
    font-size: 15pt;
    font-weight: 600;
}
QLabel#sub, QLabel#hint, QLabel#count {
    color: #808080;
    font-size: 9pt;
}
QLabel#statusOk {
    color: #2f7d32;
    font-size: 9pt;
}
QLabel#statusBad {
    color: #c62828;
    font-size: 9pt;
}
QLabel#statusIdle {
    color: #808080;
    font-size: 9pt;
}
QLabel#error {
    color: #c62828;
    border: 1px solid #e0a0a0;
    background: #fdf3f3;
    padding: 5px 8px;
}
QLineEdit, QSpinBox {
    border: 1px solid #c8c8c8;
    border-radius: 2px;
    padding: 5px 7px;
    background: #ffffff;
}
QSpinBox::up-button, QSpinBox::down-button {
    width: 0;
    height: 0;
    border: none;
}
QLineEdit:focus, QSpinBox:focus {
    border: 1px solid #2b6cb0;
}
QTextBrowser, QPlainTextEdit, QListWidget {
    border: 1px solid #c8c8c8;
    border-radius: 2px;
    background: #ffffff;
}
QPlainTextEdit#logView {
    font-family: Consolas, "Courier New", monospace;
    font-size: 9pt;
    background: #fcfcfc;
}
QPushButton {
    border: 1px solid #c8c8c8;
    border-radius: 2px;
    background: #f6f6f6;
    padding: 6px 14px;
}
QPushButton:hover {
    background: #ededed;
}
QPushButton:pressed {
    background: #e0e0e0;
}
QPushButton:disabled {
    color: #a0a0a0;
    background: #f7f7f7;
}
QPushButton[role="primary"] {
    background: #2b6cb0;
    border-color: #2b6cb0;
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
QListWidget::item {
    padding: 5px 4px;
}
QListWidget::item:selected {
    background: #dce8f6;
    color: #1a3f66;
}
QStatusBar {
    background: #fafafa;
    border-top: 1px solid #e0e0e0;
    color: #505050;
}
QStatusBar::item {
    border: none;
}
)QSS";

#endif // CHATSTYLE_H