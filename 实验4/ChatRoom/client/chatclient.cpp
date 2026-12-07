#include "chatclient.h"

#include <QAbstractSocket>
#include <QTcpSocket>
#include <QTimer>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onSocketError);

    // 连接超时：目标地址不响应时不能一直停在“正在连接…”
    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    m_connectTimer->setInterval(5000);
    connect(m_connectTimer, &QTimer::timeout, this, [this] {
        if (!isConnected()) {
            m_manualClose = true;
            m_socket->abort();
            m_manualClose = false;
            emit errorOccurred(QStringLiteral("连接超时（5 秒内没有响应）"));
        }
    });
}

bool ChatClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

QString ChatClient::peerText() const
{
    return m_peerText;
}

void ChatClient::connectToServer(const QString &host, quint16 port)
{
    m_reader.clear();
    m_manualClose = false;
    m_peerText = QStringLiteral("%1:%2").arg(host).arg(port);
    m_socket->abort();
    m_socket->connectToHost(host, port);
    m_connectTimer->start();
}

void ChatClient::disconnectFromServer()
{
    m_manualClose = true;
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->flush();
        m_socket->disconnectFromHost();
    }
}

void ChatClient::killSocket()
{
    m_manualClose = true;
    m_socket->abort();               // 立即关闭，对端看到的是连接重置而不是正常关闭
}

void ChatClient::send(const QJsonObject &object)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(chat::encode(object));
}

void ChatClient::onConnected()
{
    m_connectTimer->stop();
    emit connected();
}

void ChatClient::onDisconnected()
{
    m_connectTimer->stop();
    const QString reason = m_manualClose ? QStringLiteral("已主动断开") : QStringLiteral("服务器已断开连接");
    m_manualClose = false;
    emit disconnected(reason);
}

void ChatClient::onReadyRead()
{
    const QByteArray data = m_socket->readAll();
    QList<QJsonObject> messages;
    QString error;
    if (!m_reader.feed(data, &messages, &error)) {
        emit errorOccurred(error);
        return;
    }
    for (const QJsonObject &object : messages)
        emit frameReceived(object);
}

void ChatClient::onSocketError()
{
    if (m_manualClose)
        return;
    m_connectTimer->stop();

    // Qt 没装中文翻译，errorString() 是英文，这里按错误类型给出中文提示
    QString text;
    switch (m_socket->error()) {
    case QAbstractSocket::ConnectionRefusedError:
        text = QStringLiteral("连接被拒绝：%1 没有程序监听").arg(m_peerText);
        break;
    case QAbstractSocket::HostNotFoundError:
        text = QStringLiteral("找不到服务器：%1").arg(m_socket->peerName());
        break;
    case QAbstractSocket::SocketTimeoutError:
        text = QStringLiteral("连接超时");
        break;
    default:
        text = m_socket->errorString();
        break;
    }
    emit errorOccurred(text);
}