#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class AboutDialog;
class CodeEditor;
class FindDialog;
class QLabel;
class QTextCursor;
class QTimer;
class ReplaceDialog;

namespace Ui {
class MainWindow;
}

/**
 * 简易文本编辑器的主窗口。
 *
 * 界面（菜单栏、工具栏、状态栏、编辑器）在 mainwindow.ui 中由 Qt Designer 设计，
 * 本类负责把 Action 与具体操作连接起来，并维护“当前文件路径 + 修改状态 + 窗口标题”
 * 三者的一致性。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    CodeEditor *editor() const { return m_editor; }
    QString currentFilePath() const { return m_filePath; }

    // 查找/替换对话框（懒创建），供演示与自动化测试复用
    FindDialog *findDialog();
    ReplaceDialog *replaceDialog();

    // 供自动化演示与测试直接调用（不经过文件对话框）
    bool openFile(const QString &path);
    bool saveFileTo(const QString &path);
    void applyEditorFont(const QFont &font);
    void applyTextColor(const QColor &color);
    void applyBackgroundColor(const QColor &color);
    void showAboutDialog();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // 文件
    void newFile();
    void openFileDialog();
    bool saveFile();
    bool saveFileAs();

    // 编辑
    void updateEditActions();

    // 格式
    void chooseFont();
    void chooseFontColor();
    void chooseBackgroundColor();
    void toggleWordWrap(bool enabled);
    void toggleLineNumbers(bool enabled);
    void toggleAutoSave(bool enabled);

    // 视图
    void toggleToolBars(bool visible);

    // 定时自动保存
    void autoSave();
    void updateAutoSaveState();

    // 查找与替换
    void showFindDialog();
    void showReplaceDialog();
    void findNext();            // 来自查找对话框
    void replaceFindNext();     // 来自替换对话框
    void replaceOne();
    void replaceAll();

    // 状态刷新
    void updateStatusBar();
    void updateWindowTitle();

private:
    bool maybeSave();
    QString displayFileName() const;
    void findTextFrom(QWidget *origin);
    bool selectionMatches(const QString &text, bool caseSensitive, bool wholeWord,
                          const QTextCursor &cursor) const;

    Ui::MainWindow *ui = nullptr;
    CodeEditor *m_editor = nullptr;

    QString m_filePath;        // 当前文件路径，空表示“未保存过的新文件”
    QString m_lastDirectory;   // 上一次打开/保存的目录

    QLabel *m_labelPosition = nullptr;
    QLabel *m_labelChars = nullptr;
    QLabel *m_labelModified = nullptr;
    QLabel *m_labelAutoSave = nullptr;

    QTimer *m_autoSaveTimer = nullptr;
    FindDialog *m_findDialog = nullptr;
    ReplaceDialog *m_replaceDialog = nullptr;
};

#endif // MAINWINDOW_H
