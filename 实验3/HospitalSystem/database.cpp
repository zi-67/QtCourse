#include "database.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

Database &Database::instance()
{
    static Database db;
    return db;
}

QStringList Database::drivers()
{
    return QSqlDatabase::drivers();
}

bool Database::open(const QString &filePath, QString *error)
{
    close();

    const QFileInfo info(filePath);
    QDir dir = info.absoluteDir();
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        m_error = QStringLiteral("无法创建数据目录：%1").arg(dir.absolutePath());
        if (error)
            *error = m_error;
        return false;
    }
    const QFileInfo dirInfo(info.absolutePath());
    if (!dirInfo.isReadable() || !dirInfo.isWritable()) {
        m_error = QStringLiteral("数据目录没有读写权限：%1").arg(info.absolutePath());
        if (error)
            *error = m_error;
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("hospital"));
    m_db.setDatabaseName(filePath);
    if (!m_db.open()) {
        m_error = QStringLiteral("打开 SQLite 数据库失败：%1").arg(m_db.lastError().text());
        if (error)
            *error = m_error;
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("hospital"));
        return false;
    }
    m_path = filePath;

    // 外键约束默认关闭，显式打开以保证医生—科室的引用完整性
    QSqlQuery pragma(m_db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    QString err;
    if (!createTables(&err) || !seedData(&err)) {
        m_error = err;
        if (error)
            *error = m_error;
        close();
        return false;
    }
    m_error.clear();
    return true;
}

void Database::close()
{
    if (m_db.isOpen())
        m_db.close();
    m_db = QSqlDatabase();
    if (QSqlDatabase::contains(QStringLiteral("hospital")))
        QSqlDatabase::removeDatabase(QStringLiteral("hospital"));
    m_path.clear();
}

bool Database::isOpen() const
{
    return m_db.isOpen();
}

bool Database::execSql(const QString &sql, QString *error)
{
    QSqlQuery query(m_db);
    if (query.exec(sql))
        return true;
    if (error)
        *error = query.lastError().text();
    return false;
}

bool Database::createTables(QString *error)
{
    // 表结构与任务书给出的 E-R 图一致，字段长度按实际需要收敛：
    //   ID 使用自增整数主键；ID_CARD 固定 18 位；手机号 11 位；身高、体重使用 REAL。
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS users ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " fullname TEXT NOT NULL,"
            " username TEXT NOT NULL UNIQUE,"
            " password TEXT NOT NULL,"
            " role TEXT NOT NULL DEFAULT '医生',"
            " created_at TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS departments ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " code TEXT NOT NULL UNIQUE,"
            " name TEXT NOT NULL UNIQUE,"
            " location TEXT,"
            " phone TEXT)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS patients ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " id_card TEXT NOT NULL UNIQUE,"
            " name TEXT NOT NULL,"
            " sex TEXT NOT NULL CHECK (sex IN ('男','女')),"
            " dob TEXT NOT NULL,"
            " height REAL,"
            " weight REAL,"
            " mobile TEXT,"
            " age INTEGER,"
            " created_at TEXT NOT NULL DEFAULT (datetime('now','localtime')))"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS doctors ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " emp_no TEXT NOT NULL UNIQUE,"
            " name TEXT NOT NULL,"
            " dept_id INTEGER REFERENCES departments(id),"
            " title TEXT,"
            " phone TEXT)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS logs ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " username TEXT,"
            " event TEXT NOT NULL,"
            " detail TEXT,"
            " created_at TEXT NOT NULL)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patients_name ON patients(name)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patients_mobile ON patients(mobile)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_logs_time ON logs(created_at)"),
    };

    QSqlQuery query(m_db);
    for (const QString &sql : statements) {
        if (!query.exec(sql)) {
            if (error)
                *error = QStringLiteral("建表失败：%1\nSQL：%2")
                             .arg(query.lastError().text(), sql);
            return false;
        }
    }
    return true;
}

bool Database::seedData(QString *error)
{
    QSqlQuery count(m_db);
    if (!count.exec(QStringLiteral("SELECT COUNT(*) FROM users")) || !count.next()) {
        if (error)
            *error = QStringLiteral("读取用户表失败：%1").arg(count.lastError().text());
        return false;
    }
    if (count.value(0).toInt() > 0)
        return true; // 已有数据，不重复写入

    if (!m_db.transaction()) {
        if (error)
            *error = QStringLiteral("无法开启事务：%1").arg(m_db.lastError().text());
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO users(fullname, username, password, role, created_at) VALUES(?,?,?,?,?)"));
    const struct { const char *fullname; const char *username; const char *pwd; const char *role; } users[] = {
        {"系统管理员", "admin", "admin123", "管理员"},
        {"王海燕", "wanghaiyan", "doctor123", "医生"},
        {"陈晓", "chenxiao", "nurse123", "护士"},
    };
    for (const auto &u : users) {
        query.addBindValue(QString::fromUtf8(u.fullname));
        query.addBindValue(QString::fromUtf8(u.username));
        query.addBindValue(hashPassword(QString::fromUtf8(u.pwd)));
        query.addBindValue(QString::fromUtf8(u.role));
        query.addBindValue(QStringLiteral("2026-11-20 08:30:00"));
        if (!query.exec()) {
            m_db.rollback();
            if (error)
                *error = QStringLiteral("写入用户数据失败：%1").arg(query.lastError().text());
            return false;
        }
    }

    query.prepare(QStringLiteral(
        "INSERT INTO departments(code, name, location, phone) VALUES(?,?,?,?)"));
    const struct { const char *code; const char *name; const char *loc; const char *phone; } depts[] = {
        {"NK", "内科", "门诊楼 2 层", "0769-22861001"},
        {"WK", "外科", "门诊楼 3 层", "0769-22861002"},
        {"EK", "儿科", "门诊楼 1 层", "0769-22861003"},
        {"FCK", "妇产科", "住院部 5 层", "0769-22861004"},
        {"GK", "骨科", "住院部 3 层", "0769-22861005"},
        {"JZK", "急诊科", "急诊楼 1 层", "0769-22861006"},
    };
    for (const auto &d : depts) {
        query.addBindValue(QString::fromUtf8(d.code));
        query.addBindValue(QString::fromUtf8(d.name));
        query.addBindValue(QString::fromUtf8(d.loc));
        query.addBindValue(QString::fromUtf8(d.phone));
        if (!query.exec()) {
            m_db.rollback();
            if (error)
                *error = QStringLiteral("写入科室数据失败：%1").arg(query.lastError().text());
            return false;
        }
    }

    query.prepare(QStringLiteral(
        "INSERT INTO doctors(emp_no, name, dept_id, title, phone) VALUES(?,?,?,?,?)"));
    const struct { const char *no; const char *name; int dept; const char *title; const char *phone; } doctors[] = {
        {"D001", "王海燕", 1, "主任医师", "13800000001"},
        {"D002", "李强", 2, "副主任医师", "13800000002"},
        {"D003", "陈晓", 3, "主治医师", "13800000003"},
        {"D004", "刘芳", 4, "副主任医师", "13800000004"},
        {"D005", "张伟", 5, "主治医师", "13800000005"},
        {"D006", "赵磊", 6, "住院医师", "13800000006"},
    };
    for (const auto &d : doctors) {
        query.addBindValue(QString::fromUtf8(d.no));
        query.addBindValue(QString::fromUtf8(d.name));
        query.addBindValue(d.dept);
        query.addBindValue(QString::fromUtf8(d.title));
        query.addBindValue(QString::fromUtf8(d.phone));
        if (!query.exec()) {
            m_db.rollback();
            if (error)
                *error = QStringLiteral("写入医生数据失败：%1").arg(query.lastError().text());
            return false;
        }
    }

    query.prepare(QStringLiteral(
        "INSERT INTO patients(id_card, name, sex, dob, height, weight, mobile, age, created_at)"
        " VALUES(?,?,?,?,?,?,?,?,?)"));
    const struct {
        const char *card; const char *name; const char *sex; const char *dob;
        double height; double weight; const char *mobile; const char *created;
    } patients[] = {
        {"441900198503125518", "陈志强", "男", "1985-03-12", 172.0, 68.5, "13800000007", "2026-11-20 09:12:00"},
        {"441900197811052426", "林淑芬", "女", "1978-11-05", 160.0, 55.0, "13800000008", "2026-11-20 10:05:00"},
        {"441900199207213317", "黄浩然", "男", "1992-07-21", 178.0, 75.2, "13800000009", "2026-11-21 14:20:00"},
        {"441900200102184028", "赵敏", "女", "2001-02-18", 165.0, 52.8, "13800000010", "2026-11-22 08:48:00"},
        {"441900196309305010", "周建国", "男", "1963-09-30", 170.0, 71.0, "13800000011", "2026-11-23 11:32:00"},
        {"441900199612094645", "吴小燕", "女", "1996-12-09", 158.0, 49.6, "13800000012", "2026-11-24 15:10:00"},
        {"441900198804255532", "郑伟", "男", "1988-04-25", 175.0, 80.1, "13800000013", "2026-11-25 09:26:00"},
        {"441900197206144123", "孙丽华", "女", "1972-06-14", 162.0, 61.3, "13800000014", "2026-11-26 16:44:00"},
        {"441900201008083614", "马俊杰", "男", "2010-08-08", 145.0, 38.4, "13800000015", "2026-11-27 10:18:00"},
        {"441900199910024527", "何静", "女", "1999-10-02", 167.0, 54.9, "13800000016", "2026-11-28 13:52:00"},
        {"441900195501195016", "罗天成", "男", "1955-01-19", 168.0, 66.7, "13800000017", "2026-11-29 09:05:00"},
        {"441900200405274425", "高雪", "女", "2004-05-27", 170.0, 50.2, "13800000018", "2026-11-30 08:40:00"},
    };
    for (const auto &p : patients) {
        const QDate dob = QDate::fromString(QString::fromUtf8(p.dob), QStringLiteral("yyyy-MM-dd"));
        query.addBindValue(QString::fromUtf8(p.card));
        query.addBindValue(QString::fromUtf8(p.name));
        query.addBindValue(QString::fromUtf8(p.sex));
        query.addBindValue(QString::fromUtf8(p.dob));
        query.addBindValue(p.height);
        query.addBindValue(p.weight);
        query.addBindValue(QString::fromUtf8(p.mobile));
        query.addBindValue(ageFromDob(dob));
        query.addBindValue(QString::fromUtf8(p.created));
        if (!query.exec()) {
            m_db.rollback();
            if (error)
                *error = QStringLiteral("写入患者数据失败：%1").arg(query.lastError().text());
            return false;
        }
    }

    if (!m_db.commit()) {
        m_db.rollback();
        if (error)
            *error = QStringLiteral("提交初始数据失败：%1").arg(m_db.lastError().text());
        return false;
    }
    return true;
}

bool Database::log(const QString &user, const QString &event, const QString &detail)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO logs(username, event, detail, created_at) VALUES(?,?,?,?)"));
    query.addBindValue(user);
    query.addBindValue(event);
    query.addBindValue(detail);
    query.addBindValue(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    return query.exec();
}

QString Database::hashPassword(const QString &plain)
{
    // 数据库中不保存明文口令：加盐后做 SHA-256，十六进制小写保存（64 字符）
    const QByteArray salted = QByteArrayLiteral("hospital::") + plain.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(salted, QCryptographicHash::Sha256).toHex());
}

int Database::ageFromDob(const QDate &dob)
{
    if (!dob.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - dob.year();
    if (today.month() < dob.month() || (today.month() == dob.month() && today.day() < dob.day()))
        --age;
    return qMax(age, 0);
}
