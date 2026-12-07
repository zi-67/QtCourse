#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "chatprotocol.h"

class QTcpSocket;
class QTimer;

// 客户端只用一个 QTcpSocket，全部走信号槽，不做阻塞等待，
// 所以收发消息时界面不会卡住。
class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    void killSocket();               // 不发 FIN 直接 abort，模拟进程被杀
    bool isConnected() const;
    QString peerText() const;

    void send(const QJsonObject &object);

signals:
    void connected();
    void disconnected(const QString &reason);
    void frameReceived(const QJsonObject &object);
    void errorOccurred(const QString &text);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError();

private:
    QTcpSocket *m_socket = nullptr;
    QTimer *m_connectTimer = nullptr;
    chat::FrameReader m_reader;
    QString m_peerText;
    bool m_manualClose = false;
};

#endif // CHATCLIENT_H