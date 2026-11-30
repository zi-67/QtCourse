#ifndef DEPARTMENTDIALOG_H
#define DEPARTMENTDIALOG_H

#include <QDialog>
#include <QSqlRecord>

class QLabel;
class QLineEdit;

// 新增 / 编辑科室
class DepartmentDialog : public QDialog
{
    Q_OBJECT
public:
    enum Mode { Add, Edit };

    explicit DepartmentDialog(Mode mode, QWidget *parent = nullptr);

    void setDepartment(const QSqlRecord &record);

    QString code() const;
    QString departmentName() const;
    QString location() const;
    QString phone() const;
    int departmentId() const { return m_departmentId; }

protected:
    void accept() override;

private:
    bool validate(QString *error) const;

    Mode m_mode;
    int m_departmentId = -1;

    QLineEdit *m_codeEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_locationEdit = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
};

#endif // DEPARTMENTDIALOG_H
