#include "patientdialog.h"

#include "database.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSqlError>
#include <QSqlField>
#include <QSqlQuery>
#include <QVBoxLayout>

namespace {

QString escaped(const QString &text)
{
    return text.toHtmlEscaped();
}

} // namespace

PatientDialog::PatientDialog(Mode mode, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
{
    setObjectName(QStringLiteral("patientDialog"));
    setWindowTitle(mode == Add ? QStringLiteral("新增患者") : QStringLiteral("编辑患者信息"));
    setModal(true);
    setMinimumWidth(520);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 22, 26, 20);
    root->setSpacing(12);

    auto *title = new QLabel(mode == Add ? QStringLiteral("新增患者")
                                         : QStringLiteral("编辑患者信息"),
                             this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("带 * 的字段为必填项；身份证号需通过 18 位校验码检查。"), this);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    subtitle->setWordWrap(true);
    root->addWidget(subtitle);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入患者姓名"));

    m_cardEdit = new QLineEdit(this);
    m_cardEdit->setObjectName(QStringLiteral("cardEdit"));
    m_cardEdit->setMaxLength(18);
    m_cardEdit->setPlaceholderText(QStringLiteral("18 位身份证号"));
    m_cardEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("\\d{0,17}[\\dXx]?")), this));

    m_sexCombo = new QComboBox(this);
    m_sexCombo->setObjectName(QStringLiteral("sexCombo"));
    m_sexCombo->addItems({QStringLiteral("男"), QStringLiteral("女")});

    m_dobEdit = new QDateEdit(QDate(1990, 1, 1), this);
    m_dobEdit->setObjectName(QStringLiteral("dobEdit"));
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setMaximumDate(QDate::currentDate());
    m_dobEdit->setMinimumDate(QDate(1900, 1, 1));

    m_ageLabel = new QLabel(this);
    m_ageLabel->setObjectName(QStringLiteral("ageLabel"));

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("heightSpin"));
    m_heightSpin->setRange(50.0, 250.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSingleStep(0.5);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_heightSpin->setValue(170.0);

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("weightSpin"));
    m_weightSpin->setRange(10.0, 300.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSingleStep(0.5);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    m_weightSpin->setValue(60.0);

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setObjectName(QStringLiteral("mobileEdit"));
    m_mobileEdit->setMaxLength(11);
    m_mobileEdit->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_mobileEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("1[3-9]\\d{0,9}")), this));

    form->addRow(QStringLiteral("姓名 *"), m_nameEdit);
    form->addRow(QStringLiteral("身份证号 *"), m_cardEdit);
    form->addRow(QStringLiteral("性别 *"), m_sexCombo);
    form->addRow(QStringLiteral("出生日期 *"), m_dobEdit);
    form->addRow(QStringLiteral("年龄"), m_ageLabel);
    form->addRow(QStringLiteral("身高"), m_heightSpin);
    form->addRow(QStringLiteral("体重"), m_weightSpin);
    form->addRow(QStringLiteral("手机号 *"), m_mobileEdit);
    root->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("errorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    root->addWidget(m_errorLabel);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    m_cancelButton = new QPushButton(QStringLiteral("取消"), this);
    m_cancelButton->setObjectName(QStringLiteral("cancelButton"));
    m_saveButton = new QPushButton(QStringLiteral("保存"), this);
    m_saveButton->setObjectName(QStringLiteral("saveButton"));
    m_saveButton->setProperty("role", QStringLiteral("primary"));
    m_saveButton->setDefault(true);
    buttons->addWidget(m_cancelButton);
    buttons->addWidget(m_saveButton);
    root->addLayout(buttons);

    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_saveButton, &QPushButton::clicked, this, &PatientDialog::accept);
    connect(m_dobEdit, &QDateEdit::dateChanged, this, &PatientDialog::updateAgeLabel);

    updateAgeLabel();
}

void PatientDialog::setPatient(const QSqlRecord &record)
{
    m_patientId = record.value(QStringLiteral("id")).toInt();
    m_nameEdit->setText(record.value(QStringLiteral("name")).toString());
    m_cardEdit->setText(record.value(QStringLiteral("id_card")).toString());
    const QString sex = record.value(QStringLiteral("sex")).toString();
    if (m_sexCombo->findText(sex) >= 0)
        m_sexCombo->setCurrentIndex(m_sexCombo->findText(sex));
    const QDate dob = QDate::fromString(record.value(QStringLiteral("dob")).toString(),
                                        QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        m_dobEdit->setDate(dob);
    const double height = record.value(QStringLiteral("height")).toDouble();
    if (height > 0)
        m_heightSpin->setValue(height);
    const double weight = record.value(QStringLiteral("weight")).toDouble();
    if (weight > 0)
        m_weightSpin->setValue(weight);
    m_mobileEdit->setText(record.value(QStringLiteral("mobile")).toString());
    setWindowTitle(QStringLiteral("编辑患者信息 - %1").arg(
        record.value(QStringLiteral("name")).toString()));
    updateAgeLabel();
}

void PatientDialog::updateAgeLabel()
{
    m_ageLabel->setText(QStringLiteral("%1 岁（按出生日期自动计算）")
                            .arg(Database::ageFromDob(m_dobEdit->date())));
}

QString PatientDialog::patientName() const
{
    return m_nameEdit->text().trimmed();
}

QString PatientDialog::idCard() const
{
    return m_cardEdit->text().trimmed().toUpper();
}

bool PatientDialog::isValidIdCard(const QString &card, QString *reason)
{
    static const QRegularExpression pattern(QStringLiteral("^\\d{17}[0-9X]$"));
    if (!pattern.match(card).hasMatch()) {
        if (reason)
            *reason = QStringLiteral("身份证号应为 18 位：前 17 位为数字，末位为数字或 X。");
        return false;
    }

    const int weights[] = {7, 9, 10, 5, 8, 4, 2, 1, 6, 3, 7, 9, 10, 5, 8, 4, 2};
    const QString checkCodes = QStringLiteral("10X98765432");
    int sum = 0;
    for (int i = 0; i < 17; ++i)
        sum += (card.at(i).digitValue()) * weights[i];
    const QChar expected = checkCodes.at(sum % 11);
    if (card.at(17) != expected) {
        if (reason)
            *reason = QStringLiteral("身份证号校验码不正确（按 GB 11643 计算末位应为 %1）。")
                          .arg(expected);
        return false;
    }
    return true;
}

bool PatientDialog::validate(QString *error) const
{
    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        *error = QStringLiteral("姓名为必填项，请输入患者姓名。");
        return false;
    }
    if (name.size() < 2) {
        *error = QStringLiteral("姓名至少 2 个字符。");
        return false;
    }

    QString card = m_cardEdit->text().trimmed().toUpper();
    if (card.isEmpty()) {
        *error = QStringLiteral("身份证号为必填项。");
        return false;
    }
    QString reason;
    if (!isValidIdCard(card, &reason)) {
        *error = reason;
        return false;
    }

    // 重复检查放在界面层，先用 SELECT 给出友好提示，数据库 UNIQUE 约束作为最后防线
    QSqlQuery dup(Database::instance().db());
    dup.prepare(QStringLiteral("SELECT name FROM patients WHERE id_card = ? AND id <> ?"));
    dup.addBindValue(card);
    dup.addBindValue(m_patientId > 0 ? m_patientId : -1);
    if (!dup.exec()) {
        *error = QStringLiteral("检查身份证号是否重复时出错：%1").arg(dup.lastError().text());
        return false;
    }
    if (dup.next()) {
        *error = QStringLiteral("身份证号 %1 已存在（患者：%2），不能重复登记。")
                     .arg(card, dup.value(0).toString());
        return false;
    }

    const QString mobile = m_mobileEdit->text().trimmed();
    if (mobile.isEmpty()) {
        *error = QStringLiteral("手机号为必填项。");
        return false;
    }
    static const QRegularExpression mobilePattern(QStringLiteral("^1[3-9]\\d{9}$"));
    if (!mobilePattern.match(mobile).hasMatch()) {
        *error = QStringLiteral("手机号应为 11 位，且以 1 开头、第二位为 3~9。");
        return false;
    }

    if (m_dobEdit->date() > QDate::currentDate()) {
        *error = QStringLiteral("出生日期不能晚于今天。");
        return false;
    }
    if (m_dobEdit->date().year() < 1900) {
        *error = QStringLiteral("出生日期超出合理范围（1900 年之后）。");
        return false;
    }
    if (m_sexCombo->currentText() != QStringLiteral("男")
        && m_sexCombo->currentText() != QStringLiteral("女")) {
        *error = QStringLiteral("请选择性别。");
        return false;
    }
    return true;
}

void PatientDialog::accept()
{
    QString error;
    if (!validate(&error)) {
        m_errorLabel->setText(QStringLiteral("⚠ ") + escaped(error));
        m_errorLabel->setVisible(true);
        return;
    }
    m_errorLabel->setVisible(false);
    QDialog::accept();
}

QSqlRecord PatientDialog::patientRecord() const
{
    QSqlRecord record;
    const auto append = [&record](const QString &name, const QVariant &value) {
        QSqlField field(name, value.metaType());
        field.setValue(value);
        record.append(field);
    };
    append(QStringLiteral("id_card"), idCard());
    append(QStringLiteral("name"), patientName());
    append(QStringLiteral("sex"), m_sexCombo->currentText());
    append(QStringLiteral("dob"), m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd")));
    append(QStringLiteral("height"), m_heightSpin->value());
    append(QStringLiteral("weight"), m_weightSpin->value());
    append(QStringLiteral("mobile"), m_mobileEdit->text().trimmed());
    append(QStringLiteral("age"), Database::ageFromDob(m_dobEdit->date()));
    return record;
}
