#include "clientworker.h"

#include "chatprotocol.h"

#include <QHostAddress>
#include <QMutexLocker>
#include <QTcpSocket>

namespace {
const int kPollIntervalMs = 10;   // 轮询粒度：兼顾延迟与 CPU 占用
}

ClientWorker::ClientWorker(int id, qintptr socketDescriptor, QObject *parent)
    : QObject(parent)
    , m_id(id)
    , m_descriptor(socketDescriptor)
{
    // 生命周期由 ChatServer 统一管理：run() 结束后由主线程 deleteLater，
    // 不能让 QThreadPool 自动 delete，否则会和主线程里的 deleteLater 重复释放。
    setAutoDelete(false);
}

QString ClientWorker::nickname() const
{
    QMutexLocker locker(&m_mutex);
    return m_nickname;
}

void ClientWorker::setNickname(const QString &nickname)
{
    QMutexLocker locker(&m_mutex);
    m_nickname = nickname;
}

QString ClientWorker::peer() const
{
    QMutexLocker locker(&m_mutex);
    return m_peer;
}

void ClientWorker::postMessage(const QJsonObject &object)
{
    QMutexLocker locker(&m_mutex);
    m_outgoing.enqueue(chat::encode(object));
}

void ClientWorker::requestStop()
{
    QMutexLocker locker(&m_mutex);
    m_stopRequested = true;
}

bool ClientWorker::stopRequested() const
{
    QMutexLocker locker(&m_mutex);
    return m_stopRequested;
}

/// 读一次套接字并把完整的 JSON 报文通过信号交给主线程。
/// 返回 false 表示这条连接应当结束（解析失败）。
bool ClientWorker::pumpIncoming(QTcpSocket &socket, chat::FrameReader &reader,
                                QString *reason)
{
    if (!socket.waitForReadyRead(kPollIntervalMs))
        return true;

    const QByteArray data = socket.readAll();
    QList<QJsonObject> messages;
    QString parseError;
    if (!reader.feed(data, &messages, &parseError)) {
        *reason = parseError;
        return false;
    }
    for (const QJsonObject &object : messages)
        emit frameReceived(m_id, object);
    return true;
}

/// 把主线程用 postMessage() 放进来的报文写出去（队列本身有锁，套接字只在本线程用）
void ClientWorker::flushOutgoing(QTcpSocket &socket)
{
    QQueue<QByteArray> pending;
    {
        QMutexLocker locker(&m_mutex);
        pending.swap(m_outgoing);
    }
    while (!pending.isEmpty())
        socket.write(pending.dequeue());
}

void ClientWorker::run()
{
    QTcpSocket socket;                       // 只属于本工作线程
    if (!socket.setSocketDescriptor(m_descriptor)) {
        emit sessionClosed(m_id, QStringLiteral("无法接管套接字"));
        return;
    }
    {
        QMutexLocker locker(&m_mutex);
        // 双栈监听时对端会显示成 ::ffff:127.0.0.1，这里转回 IPv4 便于阅读
        QHostAddress address = socket.peerAddress();
        if (address.toIPv4Address() != 0)
            address = QHostAddress(address.toIPv4Address());
        m_peer = QStringLiteral("%1:%2").arg(address.toString()).arg(socket.peerPort());
    }

    chat::FrameReader reader;
    QString reason = QStringLiteral("连接已关闭");

    while (true) {
        if (stopRequested()) {
            reason = QStringLiteral("收到退出请求");
            break;
        }
        if (socket.state() != QAbstractSocket::ConnectedState) {
            reason = QStringLiteral("连接已断开");
            break;
        }

        if (!pumpIncoming(socket, reader, &reason))
            break;

        flushOutgoing(socket);
        if (socket.bytesToWrite() > 0)
            socket.waitForBytesWritten(kPollIntervalMs);

        if (socket.state() != QAbstractSocket::ConnectedState) {
            if (socket.error() == QAbstractSocket::RemoteHostClosedError)
                reason = QStringLiteral("对端直接关闭了连接，没有收到 quit");
            else
                reason = QStringLiteral("连接异常断开：%1").arg(socket.errorString());
            break;
        }
    }

    // 尽量把退出前最后一句话发完，再主动断开
    flushOutgoing(socket);
    if (socket.state() != QAbstractSocket::UnconnectedState) {
        socket.flush();
        socket.disconnectFromHost();
        socket.waitForDisconnected(200);
    }

    emit sessionClosed(m_id, reason);
}