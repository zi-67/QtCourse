#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>

class ChatServer;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

class ServerWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);

    // 演示程序与按钮共用同一套入口
    bool startServer(quint16 port);
    void stopServer();
    bool isRunning() const { return m_running; }

private slots:
    void onToggleServer();
    void onLogMessage(const QString &text);
    void onUsersChanged(const QStringList &users);
    void onRunningChanged(bool running);

private:
    void setStatus(const QString &text, const char *state);

    ChatServer *m_server = nullptr;
    QSpinBox *m_portBox = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_userCount = nullptr;
    QListWidget *m_userList = nullptr;
    QPlainTextEdit *m_log = nullptr;
    bool m_running = false;
};

#endif // SERVERWINDOW_H