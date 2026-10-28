#include "calculator.h"
#include "ui_calculator.h"

#include <QPushButton>

namespace {
constexpr int kMaxOperandLength = 16;   // 单个操作数最多允许输入的字符数
const QString kZero = QStringLiteral("0");
}   // namespace

Calculator::Calculator(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Calculator)
    , m_operand(kZero)
{
    ui->setupUi(this);

    // 所有按键共用一个槽：按键文字即“键值”，无需为每个按钮单独写槽函数
    const QList<QPushButton *> buttons = findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        connect(button, &QPushButton::clicked, this, &Calculator::onButtonClicked);
    }

    setFocusPolicy(Qt::StrongFocus);   // 窗口本身可获取焦点，为键盘输入做准备
    setFocus();

    refreshDisplay();
}

Calculator::~Calculator()
{
    delete ui;
}

void Calculator::onButtonClicked()
{
    if (QPushButton *button = qobject_cast<QPushButton *>(sender()))
        pressKey(button->text());
}

void Calculator::pressKey(const QString &key)
{
    if (key == QStringLiteral("C")) {
        inputClear();
    } else if (key == QStringLiteral("⌫")) {
        inputBackspace();
    } else if (key == QStringLiteral(".")) {
        inputDot();
    } else if (key.size() == 1 && key.at(0).isDigit()) {
        inputDigit(key);
    }
    // 其它按键（运算符、等号）由后续步骤实现
}

void Calculator::inputDigit(const QString &digit)
{
    if (m_operand.size() >= kMaxOperandLength)
        return;     // 防止无限长的输入

    if (m_operand == kZero) {
        m_operand = digit;                              // 去掉无意义的前导 0
    } else if (m_operand == QStringLiteral("-0")) {
        m_operand = QStringLiteral("-") + digit;
    } else {
        m_operand += digit;
    }
    refreshDisplay();
}

void Calculator::inputDot()
{
    if (m_operand.contains(QLatin1Char('.')))
        return;     // 同一个操作数只允许出现一个小数点

    m_operand += QLatin1Char('.');
    refreshDisplay();
}

void Calculator::inputBackspace()
{
    if (m_operand.size() <= 1) {
        m_operand = kZero;                              // 只剩下一位时退格回到 0
    } else {
        m_operand.chop(1);
        if (m_operand.isEmpty() || m_operand == QStringLiteral("-"))
            m_operand = kZero;
    }
    refreshDisplay();
}

void Calculator::inputClear()
{
    m_operand = kZero;
    ui->labExpression->clear();
    refreshDisplay();
}

void Calculator::refreshDisplay()
{
    ui->editDisplay->setText(m_operand);
}
