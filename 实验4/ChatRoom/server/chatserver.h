#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QThreadPool>
#include <QTcpServer>

class ClientWorker;

// 监听套接字只在主线程，连接则交给线程池里的 ClientWorker。
class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool start(quint16 port, QString *error);
    void stop();

    bool isRunning() const;
    quint16 port() const { return m_port; }
    int onlineCount() const { return m_names.size(); }
    QStringList onlineUsers() const;

public slots:
    void handleFrame(int id, const QJsonObject &object);
    void handleClosed(int id, const QString &reason);

signals:
    void logMessage(const QString &text);
    void usersChanged(const QStringList &users);
    void runningChanged(bool running);

private slots:
    void onNewConnection();

private:
    void handleLogin(int id, ClientWorker *worker, const QJsonObject &object);
    void handleChat(int id, const QString &name, const QJsonObject &object);
    void handlePrivate(int id, const QString &name, const QJsonObject &object);
    void handleQuit(int id, ClientWorker *worker, const QString &name);

    void broadcast(const QJsonObject &object, int exceptId = -1);
    void sendTo(int id, const QJsonObject &object);
    void pushUserList();
    void log(const QString &text);

    class PoolServer;

    PoolServer *m_server = nullptr;
    QThreadPool m_pool;
    QHash<int, ClientWorker *> m_workers;
    QHash<int, QString> m_names;      // 连接 id → 昵称
    QSet<int> m_graceful;             // 发过 quit 的连接：正常退出，否则视为异常断开
    int m_nextId = 1;
    quint16 m_port = 0;
};

#endif // CHATSERVER_H