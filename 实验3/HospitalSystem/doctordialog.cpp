#include "doctordialog.h"

#include "database.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

DoctorDialog::DoctorDialog(Mode mode, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
{
    setObjectName(QStringLiteral("doctorDialog"));
    setWindowTitle(mode == Add ? QStringLiteral("新增医生") : QStringLiteral("编辑医生信息"));
    setModal(true);
    setMinimumWidth(500);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 22, 26, 20);
    root->setSpacing(12);

    auto *title = new QLabel(mode == Add ? QStringLiteral("新增医生")
                                         : QStringLiteral("编辑医生信息"), this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("工号在系统内唯一；科室来自“科室管理”中的记录。"), this);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    subtitle->setWordWrap(true);
    root->addWidget(subtitle);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    m_empEdit = new QLineEdit(this);
    m_empEdit->setObjectName(QStringLiteral("empEdit"));
    m_empEdit->setMaxLength(10);
    m_empEdit->setPlaceholderText(QStringLiteral("如 D007"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("doctorNameEdit"));
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("医生姓名"));

    m_deptCombo = new QComboBox(this);
    m_deptCombo->setObjectName(QStringLiteral("deptCombo"));

    m_titleCombo = new QComboBox(this);
    m_titleCombo->setObjectName(QStringLiteral("titleCombo"));
    m_titleCombo->addItems({QStringLiteral("主任医师"), QStringLiteral("副主任医师"),
                            QStringLiteral("主治医师"), QStringLiteral("住院医师")});

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setObjectName(QStringLiteral("doctorPhoneEdit"));
    m_phoneEdit->setMaxLength(12);
    m_phoneEdit->setPlaceholderText(QStringLiteral("手机号或分机号（选填）"));

    form->addRow(QStringLiteral("工号 *"), m_empEdit);
    form->addRow(QStringLiteral("姓名 *"), m_nameEdit);
    form->addRow(QStringLiteral("科室 *"), m_deptCombo);
    form->addRow(QStringLiteral("职称"), m_titleCombo);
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
    connect(save, &QPushButton::clicked, this, &DoctorDialog::accept);

    loadDepartments();
}

void DoctorDialog::loadDepartments()
{
    m_deptCombo->clear();
    QSqlQuery query(Database::instance().db());
    query.exec(QStringLiteral("SELECT id, name FROM departments ORDER BY id"));
    while (query.next())
        m_deptCombo->addItem(query.value(1).toString(), query.value(0).toInt());
}

void DoctorDialog::setDoctor(const QSqlRecord &record)
{
    m_doctorId = record.value(QStringLiteral("id")).toInt();
    m_empEdit->setText(record.value(QStringLiteral("emp_no")).toString());
    m_nameEdit->setText(record.value(QStringLiteral("name")).toString());
    const int deptId = record.value(QStringLiteral("dept_id")).toInt();
    const int index = m_deptCombo->findData(deptId);
    if (index >= 0)
        m_deptCombo->setCurrentIndex(index);
    const QString title = record.value(QStringLiteral("title")).toString();
    if (m_titleCombo->findText(title) >= 0)
        m_titleCombo->setCurrentText(title);
    m_phoneEdit->setText(record.value(QStringLiteral("phone")).toString());
    setWindowTitle(QStringLiteral("编辑医生信息 - %1")
                       .arg(record.value(QStringLiteral("name")).toString()));
}

QString DoctorDialog::empNo() const
{
    return m_empEdit->text().trimmed().toUpper();
}

QString DoctorDialog::doctorName() const
{
    return m_nameEdit->text().trimmed();
}

int DoctorDialog::departmentId() const
{
    return m_deptCombo->currentData().toInt();
}

QString DoctorDialog::title() const
{
    return m_titleCombo->currentText();
}

QString DoctorDialog::phone() const
{
    return m_phoneEdit->text().trimmed();
}

bool DoctorDialog::validate(QString *error) const
{
    const QString no = empNo();
    if (no.isEmpty()) {
        *error = QStringLiteral("工号为必填项。");
        return false;
    }
    if (!QRegularExpression(QStringLiteral("^[A-Z0-9]{2,10}$")).match(no).hasMatch()) {
        *error = QStringLiteral("工号只能由 2~10 位字母或数字组成。");
        return false;
    }
    if (doctorName().isEmpty()) {
        *error = QStringLiteral("姓名为必填项。");
        return false;
    }
    if (m_deptCombo->currentIndex() < 0) {
        *error = QStringLiteral("请选择所属科室（可先在“科室管理”中新增）。");
        return false;
    }

    QSqlQuery dup(Database::instance().db());
    dup.prepare(QStringLiteral("SELECT name FROM doctors WHERE emp_no = ? AND id <> ?"));
    dup.addBindValue(no);
    dup.addBindValue(m_doctorId > 0 ? m_doctorId : -1);
    if (!dup.exec()) {
        *error = QStringLiteral("检查工号是否重复时出错：%1").arg(dup.lastError().text());
        return false;
    }
    if (dup.next()) {
        *error = QStringLiteral("工号 %1 已被医生“%2”使用。").arg(no, dup.value(0).toString());
        return false;
    }

    const QString phone = this->phone();
    if (!phone.isEmpty()
        && !QRegularExpression(QStringLiteral("^[0-9-]{7,12}$")).match(phone).hasMatch()) {
        *error = QStringLiteral("电话应为 7~12 位数字（可含 -）。");
        return false;
    }
    return true;
}

void DoctorDialog::accept()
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
