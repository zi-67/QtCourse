#include "calculator.h"
#include "ui_calculator.h"

#include <QKeyEvent>
#include <QPushButton>

#include <cmath>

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
    , m_error(false)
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

void Calculator::keyPressEvent(QKeyEvent *event)
{
    // 带 Ctrl/Alt/Win 的组合键（如 Ctrl+C、Alt+F4）不拦截，交回系统处理
    if (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
        QWidget::keyPressEvent(event);
        return;
    }

    // 1) 先看按键产生的字符：数字和小数点在不同键盘布局下位置不同，
    //    直接用字符判断最可靠，且主键盘/小键盘自动统一
    const QString text = event->text();
    if (text.size() == 1) {
        const QChar ch = text.at(0);
        if (ch.isDigit()) {
            pressKey(QString(ch));
            event->accept();
            return;
        }
        if (ch == QLatin1Char('.') || ch == QLatin1Char('+') || ch == QLatin1Char('-')
            || ch == QLatin1Char('*') || ch == QLatin1Char('/') || ch == QLatin1Char('=')) {
            pressKey(normalizeKey(ch));
            event->accept();
            return;
        }
        if (ch == QLatin1Char('c') || ch == QLatin1Char('C')) {
            pressKey(QStringLiteral("C"));      // 字母 C 等同清除键
            event->accept();
            return;
        }
    }

    // 2) 数字键的键值兜底（不依赖 text()，主键盘与小键盘都能识别）
    if (event->key() >= Qt::Key_0 && event->key() <= Qt::Key_9) {
        pressKey(QString(QLatin1Char(static_cast<char>('0' + event->key() - Qt::Key_0))));
        event->accept();
        return;
    }

    // 3) 不产生字符的功能键（回车、退格、Esc 等）按虚拟键码映射
    QString mapped;
    switch (event->key()) {
    case Qt::Key_Plus:
        mapped = QStringLiteral("+");
        break;
    case Qt::Key_Minus:
        mapped = QStringLiteral("−");
        break;
    case Qt::Key_Asterisk:
        mapped = QStringLiteral("×");
        break;
    case Qt::Key_Slash:
        mapped = QStringLiteral("÷");
        break;
    case Qt::Key_Period:
    case Qt::Key_Comma:
        mapped = QStringLiteral(".");
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Equal:
        mapped = QStringLiteral("=");
        break;
    case Qt::Key_Backspace:
        mapped = QStringLiteral("⌫");
        break;
    case Qt::Key_Escape:
    case Qt::Key_Delete:
        mapped = QStringLiteral("C");
        break;
    case Qt::Key_F9:
        mapped = QStringLiteral("±");   // 正负号用 F9，和 Windows 计算器一致
        break;
    default:
        break;
    }

    if (mapped.isEmpty()) {
        QWidget::keyPressEvent(event);  // 其它按键不处理，交回基类
        return;
    }

    pressKey(mapped);
    event->accept();
}

QString Calculator::normalizeKey(QChar ch)
{
    // 键盘上的 ASCII 运算符 → 界面按钮上的 Unicode 符号，保证与鼠标输入同一个“键值”
    switch (ch.unicode()) {
    case u'-':
        return QStringLiteral("−");
    case u'*':
        return QStringLiteral("×");
    case u'/':
        return QStringLiteral("÷");
    default:
        return QString(ch);
    }
}

void Calculator::pressKey(const QString &key)
{
    // 出错状态下只接受“清除”与数字：数字会开始一次新的计算，其余按键忽略
    const bool isDigit = (key.size() == 1 && key.at(0).isDigit());
    if (m_error && key != QStringLiteral("C") && !isDigit)
        return;

    if (key == QStringLiteral("C")) {
        inputClear();
    } else if (key == QStringLiteral("⌫")) {
        inputBackspace();
    } else if (key == QStringLiteral("±")) {
        inputToggleSign();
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
    } else if (isDigit) {
        inputDigit(key);
    }
}

void Calculator::inputDigit(const QString &digit)
{
    if (m_error)
        resetAll();             // 出错后按数字：清空错误，开始新的计算

    if (m_waitingForOperand) {
        // 刚按过运算符或等号：这个数字是新的操作数，直接替换显示
        m_operand = digit;
        m_waitingForOperand = false;
        if (m_pendingOperator == Operator::None)
            m_expression.clear();       // 上一轮计算已经结束，清掉旧的表达式提示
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
    if (m_waitingForOperand)
        return;     // 显示的是上一个操作数或结果，等待新操作数时不允许退格修改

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
    resetAll();
    refreshDisplay();
}

void Calculator::inputToggleSign()
{
    if (m_waitingForOperand) {
        // 等待输入新操作数：从 "-0" 开始，接着输入的数字就是负数
        m_operand = QStringLiteral("-0");
        m_waitingForOperand = false;
        refreshDisplay();
        return;
    }

    if (m_operand == kZero)
        return;     // 0 取反仍是 0

    if (m_operand.startsWith(QLatin1Char('-')))
        m_operand.remove(0, 1);
    else
        m_operand.prepend(QLatin1Char('-'));
    refreshDisplay();
}

void Calculator::setOperator(Operator op)
{
    if (m_pendingOperator != Operator::None && !m_waitingForOperand) {
        // 连续运算：先把上一次挂起的运算算掉，结果成为新的左操作数
        if (!executePending())
            return;     // 计算出现异常（如除数为 0），不再继续
    } else if (m_pendingOperator == Operator::None) {
        m_accumulator = m_operand.toDouble();   // 第一个操作数：当前输入即左操作数
    }
    // 其余情况：m_waitingForOperand == true 且已有运算符 → 连按运算符，只替换运算符

    m_pendingOperator = op;
    m_waitingForOperand = true;
    m_expression = formatNumber(m_accumulator) + QLatin1Char(' ') + operatorText(op);
    refreshDisplay();
}

void Calculator::calculate()
{
    if (m_pendingOperator == Operator::None) {
        // 没有待定运算：只回显“x =”，同时把状态切成“等待新操作数”
        m_expression = m_operand + QStringLiteral(" =");
        m_waitingForOperand = true;
        refreshDisplay();
        return;
    }

    const Operator op = m_pendingOperator;
    const QString lhsText = formatNumber(m_accumulator);
    // 若右操作数还没有输入（例如 5 + = ），就把左操作数当作右操作数
    const QString rhsText = m_waitingForOperand ? lhsText : m_operand;
    if (m_waitingForOperand)
        m_operand = lhsText;

    m_expression = lhsText + operatorText(op) + rhsText + QStringLiteral(" =");

    if (!executePending())
        return;     // 除数为 0 等：已在 executePending() 内部进入错误状态

    // 计算完成后：数字开始新的计算，运算符则继续用结果参与运算
    m_pendingOperator = Operator::None;
    m_waitingForOperand = true;
    refreshDisplay();
}

bool Calculator::executePending()
{
    const double lhs = m_accumulator;
    const double rhs = m_operand.toDouble();
    double result = 0.0;

    switch (m_pendingOperator) {
    case Operator::Add:
        result = lhs + rhs;
        break;
    case Operator::Subtract:
        result = lhs - rhs;
        break;
    case Operator::Multiply:
        result = lhs * rhs;
        break;
    case Operator::Divide:
        if (qFuzzyIsNull(rhs)) {
            enterError(QStringLiteral("除数不能为 0"));    // 除数为 0：明确提示，不产生 inf/nan
            return false;
        }
        result = lhs / rhs;
        break;
    case Operator::None:
        return true;
    }

    if (!std::isfinite(result)) {
        enterError(QStringLiteral("结果超出范围"));
        return false;
    }

    m_accumulator = result;     // 结果成为下一次运算的左操作数
    m_operand = formatNumber(result);
    m_pendingOperator = Operator::None;
    return true;
}

void Calculator::resetAll()
{
    m_operand = kZero;
    m_accumulator = 0.0;
    m_pendingOperator = Operator::None;
    m_waitingForOperand = false;
    m_error = false;
    m_expression.clear();
    m_errorMessage.clear();
}

void Calculator::enterError(const QString &message)
{
    m_error = true;
    m_errorMessage = message;
    m_operand = kZero;
    m_accumulator = 0.0;
    m_pendingOperator = Operator::None;
    m_waitingForOperand = true;
    refreshDisplay();
}

void Calculator::refreshDisplay()
{
    if (m_error) {
        ui->editDisplay->setText(m_errorMessage);   // 错误提示占用显示区
        ui->labExpression->setText(m_expression);   // 表达式提示保留，便于用户定位问题
    } else {
        ui->editDisplay->setText(m_operand);
        ui->labExpression->setText(m_expression);
    }
    updateDisplayFont();    // 数字太长时自动缩小字号，避免被显示区截断
}

void Calculator::updateDisplayFont()
{
    const int length = ui->editDisplay->text().length();
    int pointSize = 26;
    if (length > 14)
        pointSize = 15;
    else if (length > 11)
        pointSize = 19;

    QFont font = ui->editDisplay->font();
    if (font.pointSize() != pointSize) {
        font.setPointSize(pointSize);
        ui->editDisplay->setFont(font);
    }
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
    if (!std::isfinite(value))
        return kZero;
    if (qFuzzyIsNull(value))
        return kZero;       // 避免出现 “-0”
    return QString::number(value, 'g', 15);
}
