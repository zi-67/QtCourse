#include "departmentdialog.h"

#include "database.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

DepartmentDialog::DepartmentDialog(Mode mode, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
{
    setObjectName(QStringLiteral("departmentDialog"));
    setWindowTitle(mode == Add ? QStringLiteral("新增科室") : QStringLiteral("编辑科室信息"));
    setModal(true);
    setMinimumWidth(480);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 22, 26, 20);
    root->setSpacing(12);

    auto *title = new QLabel(mode == Add ? QStringLiteral("新增科室")
                                         : QStringLiteral("编辑科室信息"), this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("科室编码与名称在系统内唯一；有医生归属的科室不能直接删除。"),
                                this);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    subtitle->setWordWrap(true);
    root->addWidget(subtitle);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    m_codeEdit = new QLineEdit(this);
    m_codeEdit->setObjectName(QStringLiteral("codeEdit"));
    m_codeEdit->setMaxLength(8);
    m_codeEdit->setPlaceholderText(QStringLiteral("如 NK、WK"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("departmentNameEdit"));
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("如 内科"));

    m_locationEdit = new QLineEdit(this);
    m_locationEdit->setObjectName(QStringLiteral("locationEdit"));
    m_locationEdit->setMaxLength(30);
    m_locationEdit->setPlaceholderText(QStringLiteral("如 门诊楼 2 层"));

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setObjectName(QStringLiteral("deptPhoneEdit"));
    m_phoneEdit->setMaxLength(13);
    m_phoneEdit->setPlaceholderText(QStringLiteral("科室电话（选填）"));

    form->addRow(QStringLiteral("编码 *"), m_codeEdit);
    form->addRow(QStringLiteral("名称 *"), m_nameEdit);
    form->addRow(QStringLiteral("位置"), m_locationEdit);
    form->addRow(QStringLiteral("电话"), m_phoneEdit);
    root->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("errorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    root->addWidget(m_errorLabel);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    auto *cancel = new QPushButton(QStringLiteral("取消"), this);
    cancel->setObjectName(QStringLiteral("cancelButton"));
    auto *save = new QPushButton(QStringLiteral("保存"), this);
    save->setObjectName(QStringLiteral("saveButton"));
    save->setProperty("role", QStringLiteral("primary"));
    save->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &DepartmentDialog::accept);
}

void DepartmentDialog::setDepartment(const QSqlRecord &record)
{
    m_departmentId = record.value(QStringLiteral("id")).toInt();
    m_codeEdit->setText(record.value(QStringLiteral("code")).toString());
    m_nameEdit->setText(record.value(QStringLiteral("name")).toString());
    m_locationEdit->setText(record.value(QStringLiteral("location")).toString());
    m_phoneEdit->setText(record.value(QStringLiteral("phone")).toString());
    setWindowTitle(QStringLiteral("编辑科室信息 - %1")
                       .arg(record.value(QStringLiteral("name")).toString()));
}

QString DepartmentDialog::code() const
{
    return m_codeEdit->text().trimmed().toUpper();
}

QString DepartmentDialog::departmentName() const
{
    return m_nameEdit->text().trimmed();
}

QString DepartmentDialog::location() const
{
    return m_locationEdit->text().trimmed();
}

QString DepartmentDialog::phone() const
{
    return m_phoneEdit->text().trimmed();
}

bool DepartmentDialog::validate(QString *error) const
{
    if (code().isEmpty()) {
        *error = QStringLiteral("科室编码为必填项。");
        return false;
    }
    if (!QRegularExpression(QStringLiteral("^[A-Z0-9]{2,8}$")).match(code()).hasMatch()) {
        *error = QStringLiteral("科室编码只能由 2~8 位字母或数字组成。");
        return false;
    }
    if (departmentName().isEmpty()) {
        *error = QStringLiteral("科室名称为必填项。");
        return false;
    }

    QSqlQuery dup(Database::instance().db());
    dup.prepare(QStringLiteral(
        "SELECT code, name FROM departments WHERE (code = ? OR name = ?) AND id <> ?"));
    dup.addBindValue(code());
    dup.addBindValue(departmentName());
    dup.addBindValue(m_departmentId > 0 ? m_departmentId : -1);
    if (!dup.exec()) {
        *error = QStringLiteral("检查科室是否重复时出错：%1").arg(dup.lastError().text());
        return false;
    }
    if (dup.next()) {
        *error = QStringLiteral("科室编码或名称已存在：%1 %2")
                     .arg(dup.value(0).toString(), dup.value(1).toString());
        return false;
    }

    const QString tel = phone();
    if (!tel.isEmpty()
        && !QRegularExpression(QStringLiteral("^[0-9-]{7,13}$")).match(tel).hasMatch()) {
        *error = QStringLiteral("科室电话应为 7~13 位数字（可含 -）。");
        return false;
    }
    return true;
}

void DepartmentDialog::accept()
{
    QString error;
    if (!validate(&error)) {
        m_errorLabel->setText(QStringLiteral("⚠ ") + error.toHtmlEscaped());
        m_errorLabel->setVisible(true);
        return;
    }
    m_errorLabel->setVisible(false);
    QDialog::accept();
}
