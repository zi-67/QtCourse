#ifndef DOCTORDIALOG_H
#define DOCTORDIALOG_H

#include <QDialog>
#include <QSqlRecord>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

// 新增 / 编辑医生。科室下拉框的数据来自 departments 表，
// 保存时写入 dept_id，显示时由 QSqlRelationalTableModel 关联出科室名称。
class DoctorDialog : public QDialog
{
    Q_OBJECT
public:
    enum Mode { Add, Edit };

    explicit DoctorDialog(Mode mode, QWidget *parent = nullptr);

    void setDoctor(const QSqlRecord &record);
    void loadDepartments();

    QString empNo() const;
    QString doctorName() const;
    int departmentId() const;
    QString title() const;
    QString phone() const;
    int doctorId() const { return m_doctorId; }

protected:
    void accept() override;

private:
    bool validate(QString *error) const;

    Mode m_mode;
    int m_doctorId = -1;

    QLineEdit *m_empEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_deptCombo = nullptr;
    QComboBox *m_titleCombo = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
};

#endif // DOCTORDIALOG_H
