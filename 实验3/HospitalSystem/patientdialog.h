#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QSqlRecord>

class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

// 新增 / 编辑患者信息对话框：只负责收集和校验输入，
// 数据库写入由 MainWindow 通过 QSqlTableModel 完成。
class PatientDialog : public QDialog
{
    Q_OBJECT
public:
    enum Mode { Add, Edit };

    explicit PatientDialog(Mode mode, QWidget *parent = nullptr);

    void setPatient(const QSqlRecord &record); // 编辑模式回填
    QSqlRecord patientRecord() const;          // 待写入字段（不含 id / created_at）

    QString patientName() const;
    QString idCard() const;
    int patientId() const { return m_patientId; }

    static bool isValidIdCard(const QString &card, QString *reason = nullptr);

protected:
    void accept() override;

private:
    void updateAgeLabel();
    bool validate(QString *error) const;

    Mode m_mode;
    int m_patientId = -1;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_cardEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_dobEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_mobileEdit = nullptr;
    QLabel *m_ageLabel = nullptr;
    QLabel *m_errorLabel = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_cancelButton = nullptr;
};

#endif // PATIENTDIALOG_H
