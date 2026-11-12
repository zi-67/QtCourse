#include "replacedialog.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

ReplaceDialog::ReplaceDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("替换"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(false);
    setMinimumWidth(480);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(8);

    auto *labelFind = new QLabel(tr("查找内容(&N)："), this);
    m_editFind = new QLineEdit(this);
    m_editFind->setClearButtonEnabled(true);
    labelFind->setBuddy(m_editFind);
    grid->addWidget(labelFind, 0, 0);
    grid->addWidget(m_editFind, 0, 1);

    auto *labelReplace = new QLabel(tr("替换为(&P)："), this);
    m_editReplace = new QLineEdit(this);
    m_editReplace->setClearButtonEnabled(true);
    labelReplace->setBuddy(m_editReplace);
    grid->addWidget(labelReplace, 1, 0);
    grid->addWidget(m_editReplace, 1, 1);

    m_checkCase = new QCheckBox(tr("区分大小写(&C)"), this);
    m_checkWholeWord = new QCheckBox(tr("全字匹配(&W)"), this);

    auto *optionLayout = new QHBoxLayout;
    optionLayout->setSpacing(16);
    optionLayout->addWidget(m_checkCase);
    optionLayout->addWidget(m_checkWholeWord);
    optionLayout->addStretch();
    grid->addLayout(optionLayout, 2, 0, 1, 2);

    m_labelStatus = new QLabel(tr("先“查找下一个”定位，再“替换”当前匹配项，或直接“全部替换”"), this);
    m_labelStatus->setWordWrap(true);
    m_labelStatus->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_labelStatus->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_labelStatus->setMinimumHeight(24);
    m_labelStatus->setStyleSheet(QStringLiteral("color: #555555;"));
    grid->addWidget(m_labelStatus, 3, 0, 1, 2);

    auto *btnFind = new QPushButton(tr("查找下一个(&F)"), this);
    auto *btnReplace = new QPushButton(tr("替换(&R)"), this);
    auto *btnReplaceAll = new QPushButton(tr("全部替换(&A)"), this);
    auto *btnClose = new QPushButton(tr("关闭(&L)"), this);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(btnFind);
    buttonLayout->addWidget(btnReplace);
    buttonLayout->addWidget(btnReplaceAll);
    buttonLayout->addWidget(btnClose);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);
    mainLayout->addLayout(grid);
    mainLayout->addLayout(buttonLayout);

    connect(btnFind, &QPushButton::clicked, this, &ReplaceDialog::findNextRequested);
    connect(btnReplace, &QPushButton::clicked, this, &ReplaceDialog::replaceRequested);
    connect(btnReplaceAll, &QPushButton::clicked, this, &ReplaceDialog::replaceAllRequested);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::close);
    connect(m_editFind, &QLineEdit::returnPressed, this, &ReplaceDialog::findNextRequested);
    connect(m_editFind, &QLineEdit::textEdited, this, [this] {
        m_labelStatus->setStyleSheet(QStringLiteral("color: #555555;"));
        m_labelStatus->setText(tr("先“查找下一个”定位，再“替换”当前匹配项，或直接“全部替换”"));
    });
}

QString ReplaceDialog::searchText() const
{
    return m_editFind->text();
}

QString ReplaceDialog::replacementText() const
{
    return m_editReplace->text();
}

bool ReplaceDialog::caseSensitive() const
{
    return m_checkCase->isChecked();
}

bool ReplaceDialog::wholeWord() const
{
    return m_checkWholeWord->isChecked();
}

void ReplaceDialog::setSearchText(const QString &text)
{
    if (!text.isEmpty())
        m_editFind->setText(text);
}

void ReplaceDialog::setReplacementText(const QString &text)
{
    m_editReplace->setText(text);
}

void ReplaceDialog::focusSearchField()
{
    m_editFind->setFocus();
    m_editFind->selectAll();
}

void ReplaceDialog::setStatusText(const QString &text, bool ok)
{
    m_labelStatus->setStyleSheet(ok ? QStringLiteral("color: #1a7f37;")
                                    : QStringLiteral("color: #c0392b;"));
    m_labelStatus->setText(text);
}
