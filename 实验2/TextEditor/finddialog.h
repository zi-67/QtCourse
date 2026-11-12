#ifndef FINDDIALOG_H
#define FINDDIALOG_H

#include <QDialog>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

/**
 * 查找对话框（非模态）。
 *
 * 对话框只负责收集查找条件并显示查找结果，真正的查找动作由 MainWindow 完成，
 * 通过 findNextRequested() 信号请求；MainWindow 查完后用 setStatusText() 回填结果。
 */
class FindDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindDialog(QWidget *parent = nullptr);

    QString searchText() const;
    bool caseSensitive() const;
    bool wholeWord() const;
    bool backward() const;

    void setSearchText(const QString &text);
    void focusSearchField();

    /// found = false 时以红色显示“未找到”等提示
    void setStatusText(const QString &text, bool found);

signals:
    void findNextRequested();

private:
    QLineEdit *m_lineEdit = nullptr;
    QCheckBox *m_checkCase = nullptr;
    QCheckBox *m_checkWholeWord = nullptr;
    QCheckBox *m_checkBackward = nullptr;
    QLabel *m_labelStatus = nullptr;
    QPushButton *m_btnFind = nullptr;
};

#endif // FINDDIALOG_H
