#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QJsonObject>
#include <QMainWindow>
#include <QStringList>

class ChatClient;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTextBrowser;

class ClientWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

    // 演示程序与按钮共用同一套入口
    void fillLogin(const QString &host, quint16 port, const QString &nickname);
    bool doConnect();
    void sendMessage(const QString &text, const QString &to = QString());
    void leaveRoom();
    void dropConnection();          // 模拟客户端进程异常退出
    bool loginErrorVisible() const;

private slots:
    void onConnected();
    void onDisconnected(const QString &reason);
    void onFrame(const QJsonObject &object);
    void onError(const QString &text);
    void onSendClicked();
    void onLeaveClicked();

private:
    void setStatus(const QString &text, const char *state);
    void appendLine(const QString &html);
    void updateUsers(const QStringList &users);
    void switchToLogin(const QString &errorText);

    ChatClient *m_client = nullptr;
    QStackedWidget *m_stack = nullptr;

    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portBox = nullptr;
    QLineEdit *m_nickEdit = nullptr;
    QLabel *m_loginError = nullptr;
    QPushButton *m_connectButton = nullptr;

    QLabel *m_title = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_userCount = nullptr;
    QListWidget *m_userList = nullptr;
    QTextBrowser *m_view = nullptr;
    QLineEdit *m_input = nullptr;
    QCheckBox *m_privateBox = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_leaveButton = nullptr;

    QString m_nickname;
    QStringList m_users;
    bool m_leaving = false;
};

#endif // CLIENTWINDOW_H