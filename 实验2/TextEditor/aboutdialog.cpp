#include "aboutdialog.h"

#include <QApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSysInfo>
#include <QVBoxLayout>

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("关于 简易文本编辑器"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    setFixedWidth(520);

    // ---- 左侧：程序图标 ----
    auto *iconLabel = new QLabel(this);
    const QPixmap icon(QStringLiteral(":/icons/appicon.png"));
    iconLabel->setPixmap(icon.scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    iconLabel->setFixedWidth(84);

    // ---- 右侧：标题、版本、说明 ----
    auto *titleLabel = new QLabel(tr("简易文本编辑器"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 17pt; font-weight: bold; color: #274472;"));

    auto *versionLabel = new QLabel(tr("版本 1.0  ·  Qt Widgets 实践项目"), this);
    versionLabel->setStyleSheet(QStringLiteral("color: #666666;"));

    auto *descriptionLabel = new QLabel(
        tr("一个支持多窗口、行号显示、查找替换、字体与配色设置的文本编辑器。\n"
           "主窗口界面在 Qt Designer 中设计，工具栏与菜单栏由 Action 编辑器统一组织。"),
        this);
    descriptionLabel->setWordWrap(true);
    descriptionLabel->setStyleSheet(QStringLiteral("color: #333333;"));

    auto *infoGrid = new QGridLayout;
    infoGrid->setHorizontalSpacing(12);
    infoGrid->setVerticalSpacing(6);

    const auto addInfo = [this, infoGrid](int row, const QString &key, const QString &value,
                                          bool rich = false) {
        auto *keyLabel = new QLabel(key, this);
        keyLabel->setStyleSheet(QStringLiteral("color: #666666;"));
        auto *valueLabel = new QLabel(value, this);
        if (rich)
            valueLabel->setStyleSheet(QStringLiteral("color: #274472; font-weight: bold;"));
        infoGrid->addWidget(keyLabel, row, 0, Qt::AlignRight);
        infoGrid->addWidget(valueLabel, row, 1, Qt::AlignLeft);
    };

    addInfo(0, tr("作者："), tr("刘梓敬"));
    addInfo(1, tr("学号："), tr("2024414290421"));
    addInfo(2, tr("班级："), tr("软件四班"));
    addInfo(3, tr("运行环境："), tr("Qt %1 · %2").arg(QT_VERSION_STR, QSysInfo::prettyProductName()));
    addInfo(4, tr("构建时间："), QStringLiteral(__DATE__ " " __TIME__));

    auto *rightLayout = new QVBoxLayout;
    rightLayout->setSpacing(8);
    rightLayout->addWidget(titleLabel);
    rightLayout->addWidget(versionLabel);
    rightLayout->addSpacing(6);
    rightLayout->addWidget(descriptionLabel);
    rightLayout->addSpacing(10);
    rightLayout->addLayout(infoGrid);
    rightLayout->addStretch();

    // ---- 底部按钮 ----
    auto *btnAboutQt = new QPushButton(tr("关于 Qt(&Q)"), this);
    auto *btnOk = new QPushButton(tr("确定(&O)"), this);
    btnOk->setDefault(true);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(btnAboutQt);
    buttonLayout->addStretch();
    buttonLayout->addWidget(btnOk);

    auto *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(16);
    contentLayout->addWidget(iconLabel);
    contentLayout->addLayout(rightLayout, 1);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 16);
    mainLayout->setSpacing(14);
    mainLayout->addLayout(contentLayout);
    mainLayout->addLayout(buttonLayout);

    connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnAboutQt, &QPushButton::clicked, qApp, &QApplication::aboutQt);
}
