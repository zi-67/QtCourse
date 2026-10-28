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
    , m_accumulator(0.0)
    , m_pendingOperator(Operator::None)
    , m_waitingForOperand(false)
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
    } else if (key == QStringLiteral("=")) {
        calculate();
    } else if (key == QStringLiteral("+")) {
        setOperator(Operator::Add);
    } else if (key == QStringLiteral("−")) {
        setOperator(Operator::Subtract);
    } else if (key == QStringLiteral("×")) {
        setOperator(Operator::Multiply);
    } else if (key == QStringLiteral("÷")) {
        setOperator(Operator::Divide);
    } else if (key.size() == 1 && key.at(0).isDigit()) {
        inputDigit(key);
    }
}

void Calculator::inputDigit(const QString &digit)
{
    if (m_waitingForOperand) {
        // 刚按过运算符或等号：这个数字是新的操作数，直接替换显示
        m_operand = digit;
        m_waitingForOperand = false;
        refreshDisplay();
        return;
    }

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
    m_accumulator = 0.0;
    m_pendingOperator = Operator::None;
    m_waitingForOperand = false;
    m_expression.clear();
    refreshDisplay();
}

void Calculator::setOperator(Operator op)
{
    if (m_pendingOperator != Operator::None) {
        executePending();                   // 连续运算：先把上一次挂起的运算算掉
    } else {
        m_accumulator = m_operand.toDouble();   // 第一个操作数：把当前输入存为左操作数
    }

    m_pendingOperator = op;
    m_waitingForOperand = true;
    m_expression = formatNumber(m_accumulator) + QLatin1Char(' ') + operatorText(op);
    refreshDisplay();
}

void Calculator::calculate()
{
    if (m_pendingOperator == Operator::None) {
        // 没有待定运算：只回显“x =”
        m_expression = m_operand + QStringLiteral(" =");
        refreshDisplay();
        return;
    }

    const QString lhsText = formatNumber(m_accumulator);
    const QString rhsText = m_operand;
    const Operator op = m_pendingOperator;

    executePending();                       // 左操作数 运算符 右操作数 → 结果

    m_expression = lhsText + operatorText(op) + rhsText + QStringLiteral(" =");
    refreshDisplay();
}

void Calculator::executePending()
{
    const double rhs = m_operand.toDouble();    // 第二个操作数
    double result = m_accumulator;

    switch (m_pendingOperator) {
    case Operator::Add:
        result = m_accumulator + rhs;
        break;
    case Operator::Subtract:
        result = m_accumulator - rhs;
        break;
    case Operator::Multiply:
        result = m_accumulator * rhs;
        break;
    case Operator::Divide:
        result = m_accumulator / rhs;
        break;
    case Operator::None:
        return;
    }

    m_accumulator = result;                 // 结果成为下一次运算的左操作数
    m_operand = formatNumber(result);
    m_pendingOperator = Operator::None;
}

void Calculator::refreshDisplay()
{
    ui->editDisplay->setText(m_operand);
    ui->labExpression->setText(m_expression);
}

QString Calculator::operatorText(Operator op)
{
    switch (op) {
    case Operator::Add:
        return QStringLiteral(" + ");
    case Operator::Subtract:
        return QStringLiteral(" − ");
    case Operator::Multiply:
        return QStringLiteral(" × ");
    case Operator::Divide:
        return QStringLiteral(" ÷ ");
    case Operator::None:
        break;
    }
    return QString();
}

QString Calculator::formatNumber(double value)
{
    if (qFuzzyIsNull(value))
        return kZero;       // 避免出现 “-0”
    return QString::number(value, 'g', 15);
}
