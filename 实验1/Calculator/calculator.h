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
 *  3. 所有输入（数字、小数点、退格、清除……）都先转换成“按键字符串”，
 *     后续接入键盘事件时可以直接复用 pressKey()。
 */
class Calculator : public QWidget
{
    Q_OBJECT

public:
    explicit Calculator(QWidget *parent = nullptr);
    ~Calculator() override;

private slots:
    void onButtonClicked();     // 全部按键共用的槽函数

private:
    // ---- 按键统一入口 -------------------------------------------------
    void pressKey(const QString &key);

    // ---- 单个按键的处理 ----------------------------------------------
    void inputDigit(const QString &digit);  // 数字 0~9
    void inputDot();                        // 小数点
    void inputBackspace();                  // 退格
    void inputClear();                      // 清除（C）

    // ---- 显示 ---------------------------------------------------------
    void refreshDisplay();                  // 刷新主显示区

    Ui::Calculator *ui;

    QString m_operand;      // 当前正在输入/显示的操作数（以字符串保存，避免精度丢失）
};

#endif // CALCULATOR_H
