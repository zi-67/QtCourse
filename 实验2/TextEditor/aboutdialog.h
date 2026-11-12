#ifndef ABOUTDIALOG_H
#define ABOUTDIALOG_H

#include <QDialog>

/**
 * “关于”对话框：显示程序名称、版本、开发者信息与运行环境。
 * 界面用代码 + 布局管理器搭建（混合式 UI：主窗口用 Designer，对话框用代码）。
 */
class AboutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutDialog(QWidget *parent = nullptr);
};

#endif // ABOUTDIALOG_H
