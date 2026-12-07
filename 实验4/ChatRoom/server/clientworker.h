#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QByteArray>
#include <QJsonObject>
#include <QMutex>
#include <QObject>
#include <QQueue>
#include <QRunnable>
#include <QString>

#include "chatprotocol.h"

class QTcpSocket;

// 一个客户端连接对应一个 ClientWorker。
//
// 线程约定（报告里要能说清楚）：
//   * ClientWorker::run() 运行在线程池的工作线程里，QTcpSocket 的对象、
//     读写、waitForReadyRead 全部只在这个线程内发生；
//   * 服务器主线程不直接碰套接字，只通过 postMessage() 把待发报文塞进
//     加锁队列，由工作线程自己写出去；
//   * 收到的报文通过 Queued 信号 frameReceived 交回主线程处理。
class ClientWorker : public QObject, public QRunnable
{
    Q_OBJECT
public:
    explicit ClientWorker(int id, qintptr socketDescriptor, QObject *parent = nullptr);

    void run() override;

    /// 线程安全：把一条消息放入发送队列，工作线程会在下一轮轮询里写出
    void postMessage(const QJsonObject &object);
    /// 线程安全：请求结束（例如客户端发了 quit，或服务器正在停止）
    void requestStop();

    int id() const { return m_id; }
    QString nickname() const;
    void setNickname(const QString &nickname);
    QString peer() const;

signals:
    void frameReceived(int id, const QJsonObject &object);
    void sessionClosed(int id, const QString &reason);

private:
    bool stopRequested() const;
    bool pumpIncoming(QTcpSocket &socket, chat::FrameReader &reader, QString *reason);
    void flushOutgoing(QTcpSocket &socket);

    int m_id = 0;
    qintptr m_descriptor = -1;
    QString m_peer;
    QString m_nickname;
    mutable QMutex m_mutex;
    QQueue<QByteArray> m_outgoing;
    bool m_stopRequested = false;
};

#endif // CLIENTWORKER_H