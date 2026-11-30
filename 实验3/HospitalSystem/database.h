#ifndef DATABASE_H
#define DATABASE_H

#include <QDate>
#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVariant>

// 数据库访问的唯一入口：封装连接、建表、种子数据与操作日志。
// 采用单例（参考 https://stackoverflow.com/questions/1008019），
// 界面代码只通过本类访问数据库，不直接保存 QSqlDatabase 对象。
class Database
{
public:
    static Database &instance();

    bool open(const QString &filePath, QString *error = nullptr);
    void close();
    bool isOpen() const;
    QString path() const { return m_path; }
    QString lastError() const { return m_error; }
    QSqlDatabase db() const { return m_db; }

    // 当前 Qt 实际可用的 SQL 驱动，连接失败时用于提示
    static QStringList drivers();

    // 执行一条不需要返回结果集的语句
    bool execSql(const QString &sql, QString *error = nullptr);

    // 写入操作日志（失败不打断主流程，只返回 false）
    bool log(const QString &user, const QString &event, const QString &detail = QString());

    static QString hashPassword(const QString &plain);
    static int ageFromDob(const QDate &dob);

private:
    Database() = default;
    bool createTables(QString *error);
    bool seedData(QString *error);

    QSqlDatabase m_db;
    QString m_path;
    QString m_error;
};

#endif // DATABASE_H
