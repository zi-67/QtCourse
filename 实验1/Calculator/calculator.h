#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <QString>
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class Calculator;
}
QT_END_NAMESPACE

/**
 * 计算器主窗口。
 *
 * 设计要点：
 *  1. 界面由 Qt Designer 生成的 calculator.ui 描述，本类只负责逻辑；
 *  2. 20 个按键全部连接到同一个槽 onButtonClicked()，用 sender() 取按键文字，
 *     再交给唯一的输入入口 pressKey()，避免为每个按键重复写槽函数；
 *  3. 所有输入（数字、小数点、退格、清除、运算符、等号）都先转换成“按键字符串”，
 *     后续接入键盘事件时可以直接复用 pressKey()；
 *  4. 计算状态由“左操作数 + 待定运算符 + 当前操作数 + 是否等待新操作数 + 错误标志”描述。
 */
class Calculator : public QWidget
{
    Q_OBJECT

public:
    explicit Calculator(QWidget *parent = nullptr);
    ~Calculator() override;

protected:
    // 键盘事件：把按键映射成按钮“键值”后复用 pressKey()，与鼠标输入共用一套逻辑
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onButtonClicked();     // 全部按键共用的槽函数

private:
    // 四则运算符（None 表示当前没有挂起的运算）
    enum class Operator { None, Add, Subtract, Multiply, Divide };

    // ---- 按键统一入口 -------------------------------------------------
    void pressKey(const QString &key);

    // ---- 单个按键的处理 ----------------------------------------------
    void inputDigit(const QString &digit);  // 数字 0~9
    void inputDot();                        // 小数点
    void inputBackspace();                   // 退格
    void inputClear();                      // 清除（C）
    void inputToggleSign();                 // 正负号（±）
    void setOperator(Operator op);          // 运算符 + − × ÷
    void calculate();                       // 等号

    // ---- 计算与状态 ---------------------------------------------------
    bool executePending();                  // 执行挂起的二元运算，出错返回 false
    void resetAll();                        // 复位到初始状态
    void enterError(const QString &message); // 进入错误状态（如除数为 0）

    // ---- 显示与格式化 -------------------------------------------------
    void refreshDisplay();                  // 刷新显示区与表达式提示
    void updateDisplayFont();               // 按文本长度调整显示区字号，避免被截断
    static QString normalizeKey(QChar ch);  // 键盘字符 → 按钮符号（如 '-' → '−'）
    static QString operatorText(Operator op);
    static QString formatNumber(double value);

    Ui::Calculator *ui;

    // ---- 计算状态 -----------------------------------------------------
    QString  m_operand;                     // 当前操作数（以字符串保存，避免精度丢失）
    double   m_accumulator;                 // 左操作数 / 中间结果
    Operator m_pendingOperator;             // 待定运算符
    bool     m_waitingForOperand;           // true 表示下一次数字输入应开始新的操作数
    bool     m_error;                       // 是否处于错误状态
    QString  m_expression;                  // 表达式提示行内容
    QString  m_errorMessage;                // 错误提示内容（错误时占用显示区）
};

#endif // CALCULATOR_H
