#include "finddialog.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

FindDialog::FindDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("查找"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(false);
    setMinimumWidth(440);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);

    auto *label = new QLabel(tr("查找内容(&N)："), this);
    m_lineEdit = new QLineEdit(this);
    m_lineEdit->setClearButtonEnabled(true);
    label->setBuddy(m_lineEdit);
    grid->addWidget(label, 0, 0);
    grid->addWidget(m_lineEdit, 0, 1);

    m_checkCase = new QCheckBox(tr("区分大小写(&C)"), this);
    m_checkWholeWord = new QCheckBox(tr("全字匹配(&W)"), this);
    m_checkBackward = new QCheckBox(tr("向上查找(&U)"), this);

    auto *optionLayout = new QHBoxLayout;
    optionLayout->setSpacing(16);
    optionLayout->addWidget(m_checkCase);
    optionLayout->addWidget(m_checkWholeWord);
    optionLayout->addWidget(m_checkBackward);
    optionLayout->addStretch();
    grid->addLayout(optionLayout, 1, 0, 1, 2);

    m_labelStatus = new QLabel(tr("输入要查找的文本，按 Enter 键开始查找"), this);
    m_labelStatus->setWordWrap(true);
    m_labelStatus->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_labelStatus->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_labelStatus->setMinimumHeight(24);
    m_labelStatus->setStyleSheet(QStringLiteral("color: #555555;"));
    grid->addWidget(m_labelStatus, 2, 0, 1, 2);

    m_btnFind = new QPushButton(tr("查找下一个(&F)"), this);
    m_btnFind->setDefault(true);
    m_btnFind->setAutoDefault(true);
    auto *btnClose = new QPushButton(tr("关闭(&L)"), this);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_btnFind);
    buttonLayout->addWidget(btnClose);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);
    mainLayout->addLayout(grid);
    mainLayout->addLayout(buttonLayout);

    // 输入框回车 → 查找下一个；改条件后自动清除旧提示
    connect(m_lineEdit, &QLineEdit::returnPressed, this, &FindDialog::findNextRequested);
    connect(m_lineEdit, &QLineEdit::textEdited, this, [this] {
        m_labelStatus->setStyleSheet(QStringLiteral("color: #555555;"));
        m_labelStatus->setText(tr("输入要查找的文本，按 Enter 键开始查找"));
    });
    connect(m_btnFind, &QPushButton::clicked, this, &FindDialog::findNextRequested);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::close);
}

QString FindDialog::searchText() const
{
    return m_lineEdit->text();
}

bool FindDialog::caseSensitive() const
{
    return m_checkCase->isChecked();
}

bool FindDialog::wholeWord() const
{
    return m_checkWholeWord->isChecked();
}

bool FindDialog::backward() const
{
    return m_checkBackward->isChecked();
}

void FindDialog::setSearchText(const QString &text)
{
    if (!text.isEmpty())
        m_lineEdit->setText(text);
}

void FindDialog::focusSearchField()
{
    m_lineEdit->setFocus();
    m_lineEdit->selectAll();
}

void FindDialog::setStatusText(const QString &text, bool found)
{
    m_labelStatus->setStyleSheet(found ? QStringLiteral("color: #1a7f37;")     // 绿色
                                       : QStringLiteral("color: #c0392b;"));   // 红色
    m_labelStatus->setText(text);
}
