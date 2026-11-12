#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QPlainTextEdit>
#include <QPair>

/**
 * 带行号栏的文本编辑器控件。
 *
 * 参考 Qt 官方 Code Editor 示例（参考资料 3），从 QPlainTextEdit 派生出 CodeEditor：
 *   - 在左侧的空白区域（LineNumberArea）绘制行号；
 *   - 行号栏宽度随文档最大行号位数自动调整；
 *   - 通过 setLineNumbersVisible() 显示/隐藏行号栏。
 *
 * 该类在主窗口的 mainwindow.ui 中通过“提升（promote）”方式替换 QPlainTextEdit，
 * 因此界面设计器里看到的仍然是普通 QPlainTextEdit，运行期创建的是 CodeEditor。
 */
class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    /// 行号栏建议宽度（随行号位数变化）
    int lineNumberAreaWidth() const;

    /// 由行号栏控件回调，负责绘制可见行号
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    bool isLineNumbersVisible() const { return m_lineNumbersVisible; }
    void setLineNumbersVisible(bool visible);

    /// 当前光标位置（从 1 开始的行号、列号）
    QPair<int, int> cursorLineColumn() const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateLineNumberAreaWidth();
    void updateLineNumberArea(const QRect &rect, int dy);

private:
    QWidget *m_lineNumberArea = nullptr;
    bool m_lineNumbersVisible = true;
};

#endif // CODEEDITOR_H
