#ifndef REPLACEDIALOG_H
#define REPLACEDIALOG_H

#include <QDialog>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

/**
 * 替换对话框（非模态）。
 *
 * 与 FindDialog 一样，对话框只负责收集条件、显示结果，
 * 查找/替换的动作由 MainWindow 执行。
 */
class ReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReplaceDialog(QWidget *parent = nullptr);

    QString searchText() const;
    QString replacementText() const;
    bool caseSensitive() const;
    bool wholeWord() const;

    void setSearchText(const QString &text);
    void setReplacementText(const QString &text);
    void focusSearchField();
    void setStatusText(const QString &text, bool ok);

signals:
    void findNextRequested();
    void replaceRequested();
    void replaceAllRequested();

private:
    QLineEdit *m_editFind = nullptr;
    QLineEdit *m_editReplace = nullptr;
    QCheckBox *m_checkCase = nullptr;
    QCheckBox *m_checkWholeWord = nullptr;
    QLabel *m_labelStatus = nullptr;
};

#endif // REPLACEDIALOG_H
