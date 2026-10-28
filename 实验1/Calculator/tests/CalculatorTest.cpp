#include <QtTest>

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "calculator.h"

/**
 * 计算器逻辑自动化测试。
 *
 * 测试手段有两种，故意各走一条输入路径：
 *   - clickKeys()：用 QTest::mouseClick 逐个点按钮，模拟鼠标输入
 *   - typeKeys() ：用 QTest::keyClicks 直接发键盘事件，模拟键盘输入
 * 两者都必须得到同样的结果，用于验证“鼠标与键盘复用同一套处理逻辑”。
 */
class CalculatorTest : public QObject
{
    Q_OBJECT

private slots:
    void init();        // 每个用例开始：新建一个干净的窗口
    void cleanup();     // 每个用例结束：销毁窗口

    void testDigitAndDotInput();
    void testBackspace();
    void testClear();
    void testAdditionAndSubtraction();
    void testMultiplyAndDivide();
    void testChainedOperations();
    void testConsecutiveOperators();
    void testDivideByZero();
    void testContinueAfterEquals();
    void testOperatorAfterEquals();
    void testSignToggle();
    void testLeadingZerosAndMaxLength();
    void testLongResultDisplay();
    void testKeyboardEqualsMouse();

private:
    Calculator *m_calc = nullptr;

    QString display() const { return m_calc->findChild<QLineEdit *>(QStringLiteral("editDisplay"))->text(); }
    QString expression() const { return m_calc->findChild<QLabel *>(QStringLiteral("labExpression"))->text(); }

    QPushButton *button(const QString &name) const { return m_calc->findChild<QPushButton *>(name); }

    static QString buttonNameForKey(QChar key);

    void clickKeys(const QString &keys);    // 鼠标：逐个按钮点击
    void typeKeys(const QString &keys);     // 键盘：逐个按键输入
};

QString CalculatorTest::buttonNameForKey(QChar key)
{
    switch (key.unicode()) {
    case u'C':
        return QStringLiteral("btnClear");
    case u'⌫':
        return QStringLiteral("btnBackspace");
    case u'±':
        return QStringLiteral("btnSign");
    case u'+':
        return QStringLiteral("btnAdd");
    case u'−':
    case u'-':
        return QStringLiteral("btnSubtract");
    case u'×':
    case u'*':
        return QStringLiteral("btnMultiply");
    case u'÷':
    case u'/':
        return QStringLiteral("btnDivide");
    case u'=':
        return QStringLiteral("btnEquals");
    case u'.':
        return QStringLiteral("btnDot");
    default:
        break;
    }
    if (key.isDigit())
        return QStringLiteral("btn") + key;
    return QString();
}

void CalculatorTest::clickKeys(const QString &keys)
{
    for (const QChar key : keys) {
        const QString name = buttonNameForKey(key);
        QVERIFY2(!name.isEmpty(), qPrintable(QStringLiteral("没有对应的按钮: %1").arg(key)));
        QPushButton *btn = button(name);
        QVERIFY2(btn != nullptr, qPrintable(QStringLiteral("找不到按钮对象: %1").arg(name)));
        QTest::mouseClick(btn, Qt::LeftButton);
    }
}

void CalculatorTest::typeKeys(const QString &keys)
{
    QTest::keyClicks(m_calc, keys);
}

void CalculatorTest::init()
{
    m_calc = new Calculator;
    m_calc->show();
    QTest::qWait(1);
}

void CalculatorTest::cleanup()
{
    delete m_calc;
    m_calc = nullptr;
}

void CalculatorTest::testDigitAndDotInput()
{
    typeKeys(QStringLiteral("12.5"));
    QCOMPARE(display(), QStringLiteral("12.5"));
    qInfo("输入 12.5 -> 显示 %s", qPrintable(display()));

    // 同一个操作数里重复输入小数点应被忽略
    clickKeys(QStringLiteral("C1.2.3"));
    QCOMPARE(display(), QStringLiteral("1.23"));
    qInfo("输入 1.2.3 -> 显示 %s", qPrintable(display()));
}

void CalculatorTest::testBackspace()
{
    clickKeys(QStringLiteral("123⌫"));
    QCOMPARE(display(), QStringLiteral("12"));
    qInfo("123 退格 -> 显示 %s", qPrintable(display()));

    clickKeys(QStringLiteral("⌫⌫"));
    QCOMPARE(display(), QStringLiteral("0"));
    qInfo("继续退格 -> 显示 %s", qPrintable(display()));

    // 等待新操作数时显示的是已锁定的左操作数，退格不应修改它
    clickKeys(QStringLiteral("12+34⌫"));
    QCOMPARE(display(), QStringLiteral("3"));
    qInfo("12+34 后按一次退格 -> 显示 %s（只退当前操作数）", qPrintable(display()));
}

void CalculatorTest::testClear()
{
    clickKeys(QStringLiteral("123+45C"));
    QCOMPARE(display(), QStringLiteral("0"));
    QCOMPARE(expression(), QString());
    qInfo("清除后 -> 显示 %s，表达式为空", qPrintable(display()));
}

void CalculatorTest::testAdditionAndSubtraction()
{
    typeKeys(QStringLiteral("12.5+3="));
    QCOMPARE(display(), QStringLiteral("15.5"));
    qInfo("键盘 12.5+3= -> %s", qPrintable(display()));

    clickKeys(QStringLiteral("C12.5−3="));
    QCOMPARE(display(), QStringLiteral("9.5"));
    qInfo("鼠标 12.5-3= -> %s", qPrintable(display()));
}

void CalculatorTest::testMultiplyAndDivide()
{
    typeKeys(QStringLiteral("2.5*4="));
    QCOMPARE(display(), QStringLiteral("10"));
    qInfo("键盘 2.5*4= -> %s", qPrintable(display()));

    clickKeys(QStringLiteral("C10÷4="));
    QCOMPARE(display(), QStringLiteral("2.5"));
    qInfo("鼠标 10÷4= -> %s", qPrintable(display()));
}

void CalculatorTest::testChainedOperations()
{
    // 连续运算：5+3=8，8+2=10（顺序执行）
    clickKeys(QStringLiteral("5+3+2="));
    QCOMPARE(display(), QStringLiteral("10"));
    QCOMPARE(expression(), QStringLiteral("8 + 2 ="));
    qInfo("5+3+2= -> 显示 %s，提示 %s", qPrintable(display()), qPrintable(expression()));
}

void CalculatorTest::testConsecutiveOperators()
{
    // 连按两个运算符：应只替换运算符，不能先用第一个操作数运算一次
    clickKeys(QStringLiteral("5+*3="));
    QCOMPARE(display(), QStringLiteral("15"));
    qInfo("5+×3= -> 显示 %s（期望 15）", qPrintable(display()));

    // 连按三个运算符同样只保留最后一个
    clickKeys(QStringLiteral("C5+*÷2="));
    QCOMPARE(display(), QStringLiteral("2.5"));
    qInfo("5+×÷2= -> 显示 %s（期望 2.5）", qPrintable(display()));
}

void CalculatorTest::testDivideByZero()
{
    typeKeys(QStringLiteral("8/0="));
    QCOMPARE(display(), QStringLiteral("除数不能为 0"));
    QCOMPARE(expression(), QStringLiteral("8 ÷ 0 ="));
    qInfo("8÷0= -> 显示错误提示(共 %lld 个字符)",
          static_cast<long long>(display().length()));

    // 错误状态下按运算符/等号无效，按数字开始一次新的计算
    typeKeys(QStringLiteral("+"));
    QCOMPARE(display(), QStringLiteral("除数不能为 0"));
    typeKeys(QStringLiteral("5"));
    QCOMPARE(display(), QStringLiteral("5"));
    qInfo("出错后按 5 -> 显示 %s（错误状态自动复位）", qPrintable(display()));

    clickKeys(QStringLiteral("C0÷0="));
    QCOMPARE(display(), QStringLiteral("除数不能为 0"));
    qInfo("0÷0= -> 显示错误提示(共 %lld 个字符)", static_cast<long long>(display().length()));
}

void CalculatorTest::testContinueAfterEquals()
{
    // 计算完成后继续输入数字：应开始一次全新的计算，而不是拼接在结果后面
    typeKeys(QStringLiteral("2+3="));
    QCOMPARE(display(), QStringLiteral("5"));
    typeKeys(QStringLiteral("4"));
    QCOMPARE(display(), QStringLiteral("4"));
    QCOMPARE(expression(), QString());
    qInfo("2+3= 后再按 4 -> 显示 %s", qPrintable(display()));
}

void CalculatorTest::testOperatorAfterEquals()
{
    // 计算完成后按运算符：应把结果当作左操作数继续运算
    clickKeys(QStringLiteral("2+3=*2="));
    QCOMPARE(display(), QStringLiteral("10"));
    qInfo("2+3= 后再 ×2= -> 显示 %s", qPrintable(display()));
}

void CalculatorTest::testSignToggle()
{
    clickKeys(QStringLiteral("2.5×±3="));
    QCOMPARE(display(), QStringLiteral("-7.5"));
    qInfo("2.5×±3= -> 显示 %s", qPrintable(display()));
}

void CalculatorTest::testLeadingZerosAndMaxLength()
{
    clickKeys(QStringLiteral("0005"));
    QCOMPARE(display(), QStringLiteral("5"));
    qInfo("输入 0005 -> 显示 %s（去掉多余前导 0）", qPrintable(display()));

    clickKeys(QStringLiteral("C12345678901234567890"));
    QCOMPARE(display().length(), 16);
    qInfo("连续输入 20 位数字 -> 实际长度 %lld", static_cast<long long>(display().length()));
}

void CalculatorTest::testLongResultDisplay()
{
    typeKeys(QStringLiteral("10/3="));
    QCOMPARE(display(), QStringLiteral("3.33333333333333"));
    qInfo("10÷3= -> 显示 %s（15 位有效数字）", qPrintable(display()));

    typeKeys(QStringLiteral("c0.1+0.2="));
    QCOMPARE(display(), QStringLiteral("0.3"));
    qInfo("0.1+0.2= -> 显示 %s（无浮点尾数噪声）", qPrintable(display()));
}

void CalculatorTest::testKeyboardEqualsMouse()
{
    // 同一串按键分别用鼠标和键盘输入，结果必须完全一致
    const QString sequence = QStringLiteral("12.5*3+7=");

    clickKeys(QStringLiteral("12.5×3+7="));
    const QString byMouse = display();

    typeKeys(QStringLiteral("c"));
    typeKeys(sequence);
    const QString byKeyboard = display();

    QCOMPARE(byKeyboard, byMouse);
    QCOMPARE(byKeyboard, QStringLiteral("44.5"));
    qInfo("鼠标 %s -> %s ；键盘 %s -> %s（一致）",
          qPrintable(sequence), qPrintable(byMouse),
          qPrintable(sequence), qPrintable(byKeyboard));
}

QTEST_MAIN(CalculatorTest)
#include "CalculatorTest.moc"
