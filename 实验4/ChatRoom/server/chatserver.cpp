#include "chatserver.h"

#include "chatprotocol.h"
#include "clientworker.h"

#include <QHostAddress>
#include <QTcpSocket>

// QTcpServer 默认会在主线程里为每个连接 new 一个 QTcpSocket；
// 这里重写 incomingConnection()，直接接管描述符，不在主线程创建套接字对象，
// 描述符交给线程池里的 ClientWorker，套接字从创建到销毁都只属于工作线程。
class ChatServer::PoolServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit PoolServer(QObject *parent = nullptr) : QTcpServer(parent) {}

signals:
    void descriptorReady(qintptr descriptor);

protected:
    void incomingConnection(qintptr socketDescriptor) override
    {
        emit descriptorReady(socketDescriptor);
    }
};

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
{
    m_pool.setMaxThreadCount(16);          // 最多 16 个连接并行处理
    m_pool.setExpiryTimeout(30000);
}

ChatServer::~ChatServer()
{
    stop();
    m_pool.waitForDone(1000);
}

bool ChatServer::isRunning() const
{
    return m_server && m_server->isListening();
}

QStringList ChatServer::onlineUsers() const
{
    QStringList users = m_names.values();
    users.sort();
    return users;
}

bool ChatServer::start(quint16 port, QString *error)
{
    if (isRunning())
        return true;

    m_server = new PoolServer(this);
    connect(m_server, &PoolServer::descriptorReady, this, [this](qintptr descriptor) {
        const int id = m_nextId++;
        auto *worker = new ClientWorker(id, descriptor);
        connect(worker, &ClientWorker::frameReceived, this, &ChatServer::handleFrame,
                Qt::QueuedConnection);
        connect(worker, &ClientWorker::sessionClosed, this, &ChatServer::handleClosed,
                Qt::QueuedConnection);
        m_workers.insert(id, worker);
        log(QStringLiteral("连接 #%1 已接受，交给线程池处理").arg(id));
        m_pool.start(worker);
    });

    if (!m_server->listen(QHostAddress::Any, port)) {
        if (error)
            *error = m_server->errorString();
        log(QStringLiteral("监听端口 %1 失败：%2").arg(port).arg(m_server->errorString()));
        delete m_server;
        m_server = nullptr;
        return false;
    }

    m_port = m_server->serverPort();
    log(QStringLiteral("服务器已启动，正在监听端口 %1").arg(m_port));
    emit runningChanged(true);
    return true;
}

void ChatServer::stop()
{
    if (!m_server)
        return;

    log(QStringLiteral("服务器正在停止，断开所有客户端连接"));
    m_server->close();
    delete m_server;
    m_server = nullptr;

    const auto workers = m_workers;
    for (ClientWorker *worker : workers)
        worker->requestStop();

    m_names.clear();
    emit usersChanged(QStringList());
    emit runningChanged(false);
    log(QStringLiteral("服务器已停止"));
}

void ChatServer::onNewConnection()
{
    // 实际连接由 PoolServer::incomingConnection 转交给线程池，这里不用处理
}

void ChatServer::handleFrame(int id, const QJsonObject &object)
{
    ClientWorker *worker = m_workers.value(id, nullptr);
    if (!worker)
        return;

    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("login")) {
        handleLogin(id, worker, object);
        return;
    }
    if (!m_names.contains(id))
        return;                            // 未登录的连接不处理聊天消息

    const QString name = m_names.value(id);
    if (type == QLatin1String("chat"))
        handleChat(id, name, object);
    else if (type == QLatin1String("private"))
        handlePrivate(id, name, object);
    else if (type == QLatin1String("quit"))
        handleQuit(id, worker, name);
}

void ChatServer::handleLogin(int id, ClientWorker *worker, const QJsonObject &object)
{
    const QString name = object.value(QStringLiteral("name")).toString().trimmed();
    if (name.isEmpty()) {
        sendTo(id, chat::makeLoginFail(QStringLiteral("昵称不能为空")));
        return;
    }
    if (m_names.values().contains(name)) {
        sendTo(id, chat::makeLoginFail(QStringLiteral("昵称“%1”已被占用，请换一个").arg(name)));
        log(QStringLiteral("昵称 %1 重复，拒绝 #%2 登录").arg(name).arg(id));
        return;
    }

    worker->setNickname(name);
    m_names.insert(id, name);
    sendTo(id, chat::makeLoginOk(name, onlineUsers()));       // 先回登录结果与在线列表
    log(QStringLiteral("#%1 %2 登录成功（%3）").arg(id).arg(name, worker->peer()));
    broadcast(chat::makeSystem(QStringLiteral("%1 加入聊天室").arg(name)), id);
    pushUserList();                                          // 再把新列表广播给所有人
}

void ChatServer::handleChat(int id, const QString &name, const QJsonObject &object)
{
    Q_UNUSED(id)
    const QString text = object.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty())
        return;
    broadcast(chat::makeChatBroadcast(name, text));
    log(QStringLiteral("%1 广播：%2").arg(name, text));
}

void ChatServer::handlePrivate(int id, const QString &name, const QJsonObject &object)
{
    const QString to = object.value(QStringLiteral("to")).toString();
    const QString text = object.value(QStringLiteral("text")).toString().trimmed();
    if (to.isEmpty() || text.isEmpty())
        return;

    int targetId = -1;
    for (auto it = m_names.constBegin(); it != m_names.constEnd(); ++it) {
        if (it.value() == to) {
            targetId = it.key();
            break;
        }
    }
    if (targetId < 0) {
        sendTo(id, chat::makeSystem(QStringLiteral("用户“%1”不在线，私聊未送达").arg(to)));
        return;
    }
    sendTo(targetId, chat::makePrivateDelivery(name, to, text));
    sendTo(id, chat::makePrivateDelivery(name, to, text));    // 回显给发送者
    log(QStringLiteral("%1 私聊 %2：%3").arg(name, to, text));
}

void ChatServer::handleQuit(int id, ClientWorker *worker, const QString &name)
{
    m_graceful.insert(id);
    log(QStringLiteral("%1 发送退出请求（quit），准备断开").arg(name));
    worker->requestStop();
}

void ChatServer::handleClosed(int id, const QString &reason)
{
    ClientWorker *worker = m_workers.take(id);
    const QString name = m_names.take(id);
    const bool graceful = m_graceful.remove(id) > 0;
    if (worker)
        worker->deleteLater();

    const QString how = (m_server == nullptr) ? QStringLiteral("服务器停止，连接关闭")
                          : graceful ? QStringLiteral("正常退出")
                                     : QStringLiteral("异常断开：%1").arg(reason);
    log(QStringLiteral("#%1 连接结束（%2）").arg(id).arg(how));

    if (!name.isEmpty()) {
        broadcast(chat::makeSystem(QStringLiteral("%1 退出聊天室").arg(name)));
        log(QStringLiteral("用户 %1 已离开，当前在线 %2 人").arg(name).arg(m_names.size()));
        pushUserList();
    }
}

void ChatServer::broadcast(const QJsonObject &object, int exceptId)
{
    const auto workers = m_workers;
    for (ClientWorker *worker : workers) {
        if (worker->id() == exceptId)
            continue;
        worker->postMessage(object);
    }
}

void ChatServer::sendTo(int id, const QJsonObject &object)
{
    if (ClientWorker *worker = m_workers.value(id, nullptr))
        worker->postMessage(object);
}

void ChatServer::pushUserList()
{
    const QStringList users = onlineUsers();
    broadcast(chat::makeUserList(users));
    emit usersChanged(users);
}

void ChatServer::log(const QString &text)
{
    emit logMessage(text);
}

#include "chatserver.moc"