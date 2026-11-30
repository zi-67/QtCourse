#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlQueryModel>
#include <QSqlRelationalTableModel>
#include <QSqlTableModel>

class QAction;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QTableView;
class QToolBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // 登录页与主界面之间、主界面各页面之间的切换
    bool login(const QString &username, const QString &password, QString *message = nullptr);
    void logout();
    void showPage(int index);
    int currentPage() const;

    // 患者查询：QSqlQuery 先取出匹配 id，再用 QSqlTableModel 的过滤条件刷新视图
    bool searchPatients(QString *message = nullptr);
    void resetPatientFilter();
    void setSearchKeyword(const QString &keyword);

    void refreshAll();
    void refreshLogs();
    void selectPatientRow(const QString &idCard);
    int patientCount() const;
    bool databaseReady() const { return m_dbReady; }
    QString databasePath() const { return m_dbPath; }
    QString currentUserName() const { return m_currentName; }
    QString currentUserRole() const { return m_currentRole; }

    QTableView *patientView() const { return m_patientView; }
    QTableView *doctorView() const { return m_doctorView; }
    QSqlTableModel *patientModel() const { return m_patientModel; }
    QSqlRelationalTableModel *doctorModel() const { return m_doctorModel; }
    QSqlQueryModel *logModel() const { return m_logModel; }
    QSqlQueryModel *sqlModel() const { return m_sqlModel; }

signals:
    void patientDataChanged();

private slots:
    void doLogin();
    void doLogout();
    void onNavChanged(int row);
    void onPatientSearch();
    void addPatient();
    void editPatient();
    void deletePatient();
    void addDoctor();
    void editDoctor();
    void deleteDoctor();
    void addDepartment();
    void editDepartment();
    void deleteDepartment();
    void runSqlQuery();
    void clearSqlEditor();
    void loadSqlSample();
    void reportDatabaseError();

private:
    void buildUi();
    QWidget *createLoginPage();
    QWidget *createShellPage();
    QWidget *createPatientPage();
    QWidget *createDoctorPage();
    QWidget *createDepartmentPage();
    QWidget *createLogPage();
    QWidget *createQueryPage();
    QWidget *createAboutPage();

    void openDatabase();
    void setupModels();
    void configurePatientModel();
    void configureDoctorModel();
    void configureDepartmentModel();

    void showLoginError(const QString &text);
    void updateHeader();
    void updatePatientCount();
    void updatePatientEmptyState();
    void updateAboutStatistics();
    void setSqlStatus(const QString &text, bool error);
    void logEvent(const QString &event, const QString &detail = QString());
    QString friendlyError(const QString &raw) const;
    bool ensureDatabase();
    int currentRowOf(QTableView *view) const;
    void selectRowByField(QTableView *view, const QString &field, const QVariant &value);

    bool m_dbReady = false;
    bool m_dbErrorReported = false;
    QString m_dbPath;
    QString m_dbError;

    QStackedWidget *m_rootStack = nullptr;
    QWidget *m_loginPage = nullptr;
    QWidget *m_shellPage = nullptr;
    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLabel *m_loginError = nullptr;
    QLabel *m_dbStatus = nullptr;
    QPushButton *m_loginButton = nullptr;

    QListWidget *m_nav = nullptr;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_pageTitle = nullptr;
    QLabel *m_pageSub = nullptr;
    QLabel *m_userLabel = nullptr;
    QLabel *m_dbLabel = nullptr;

    QToolBar *m_patientBar = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_countLabel = nullptr;
    QStackedWidget *m_patientStack = nullptr;
    QTableView *m_patientView = nullptr;
    QTableView *m_doctorView = nullptr;
    QTableView *m_departmentView = nullptr;
    QTableView *m_logView = nullptr;
    QTableView *m_sqlView = nullptr;

    QPlainTextEdit *m_sqlEdit = nullptr;
    QLabel *m_sqlStatus = nullptr;
    QLabel *m_emptyHint = nullptr;
    QLabel *m_aboutStats = nullptr;
    QLabel *m_aboutDbPath = nullptr;

    QSqlTableModel *m_patientModel = nullptr;
    QSqlRelationalTableModel *m_doctorModel = nullptr;
    QSqlTableModel *m_departmentModel = nullptr;
    QSqlQueryModel *m_logModel = nullptr;
    QSqlQueryModel *m_sqlModel = nullptr;

    QString m_currentUser;
    QString m_currentName;
    QString m_currentRole;
};

#endif // MAINWINDOW_H
