#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

// 聊天室通信协议：4 字节大端长度 + UTF-8 JSON 文本。
//
// TCP 是字节流，没有消息边界，一次 readAll() 可能拿到半个 JSON，
// 也可能拿到两条拼在一起的 JSON，所以必须自己做“定长包头 + 包体”的封包。

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTime>

namespace chat {

const int kMaxFrameSize = 1024 * 1024;   // 单条报文上限 1 MB，防止恶意超长包

/// 把一条 JSON 消息封装成“长度 + 内容”的帧
inline QByteArray encode(const QJsonObject &object)
{
    const QByteArray body = QJsonDocument(object).toJson(QJsonDocument::Compact);
    const quint32 length = static_cast<quint32>(body.size());
    QByteArray frame;
    frame.resize(4);
    frame[0] = static_cast<char>((length >> 24) & 0xFF);
    frame[1] = static_cast<char>((length >> 16) & 0xFF);
    frame[2] = static_cast<char>((length >> 8) & 0xFF);
    frame[3] = static_cast<char>(length & 0xFF);
    frame.append(body);
    return frame;
}

/// 粘包/半包处理器：喂入原始字节，吐出完整的 JSON 对象
class FrameReader
{
public:
    bool feed(const QByteArray &data, QList<QJsonObject> *messages, QString *error)
    {
        m_buffer.append(data);

        while (m_buffer.size() >= 4) {
            const quint32 length = (static_cast<quint32>(static_cast<unsigned char>(m_buffer[0])) << 24)
                                   | (static_cast<quint32>(static_cast<unsigned char>(m_buffer[1])) << 16)
                                   | (static_cast<quint32>(static_cast<unsigned char>(m_buffer[2])) << 8)
                                   | static_cast<quint32>(static_cast<unsigned char>(m_buffer[3]));
            if (length == 0 || length > static_cast<quint32>(kMaxFrameSize)) {
                if (error)
                    *error = QStringLiteral("报文长度非法：%1").arg(length);
                m_buffer.clear();
                return false;
            }
            if (m_buffer.size() < 4 + static_cast<int>(length))
                break;                      // 半包，等下一次 readyRead

            const QByteArray body = m_buffer.mid(4, static_cast<int>(length));
            m_buffer.remove(0, 4 + static_cast<int>(length));

            QJsonParseError parseError{};
            const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                if (error)
                    *error = QStringLiteral("JSON 解析失败：%1").arg(parseError.errorString());
                return false;
            }
            if (messages)
                messages->append(document.object());
        }
        return true;
    }

    void clear() { m_buffer.clear(); }
    int buffered() const { return m_buffer.size(); }

private:
    QByteArray m_buffer;
};

inline QString nowText()
{
    return QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
}

// ---- 各类消息的构造 ----

inline QJsonObject makeLogin(const QString &name)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login"));
    object.insert(QStringLiteral("name"), name);
    return object;
}

inline QJsonObject makeLoginOk(const QString &name, const QStringList &users)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login_ok"));
    object.insert(QStringLiteral("name"), name);
    object.insert(QStringLiteral("users"), QJsonArray::fromStringList(users));
    return object;
}

inline QJsonObject makeLoginFail(const QString &reason)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login_fail"));
    object.insert(QStringLiteral("reason"), reason);
    return object;
}

inline QJsonObject makeChat(const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("chat"));
    object.insert(QStringLiteral("text"), text);
    return object;
}

inline QJsonObject makeChatBroadcast(const QString &from, const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("chat"));
    object.insert(QStringLiteral("from"), from);
    object.insert(QStringLiteral("text"), text);
    object.insert(QStringLiteral("time"), nowText());
    return object;
}

inline QJsonObject makePrivate(const QString &to, const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("private"));
    object.insert(QStringLiteral("to"), to);
    object.insert(QStringLiteral("text"), text);
    return object;
}

inline QJsonObject makePrivateDelivery(const QString &from, const QString &to, const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("private"));
    object.insert(QStringLiteral("from"), from);
    object.insert(QStringLiteral("to"), to);
    object.insert(QStringLiteral("text"), text);
    object.insert(QStringLiteral("time"), nowText());
    return object;
}

inline QJsonObject makeSystem(const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("system"));
    object.insert(QStringLiteral("text"), text);
    object.insert(QStringLiteral("time"), nowText());
    return object;
}

inline QJsonObject makeUserList(const QStringList &users)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("userlist"));
    object.insert(QStringLiteral("users"), QJsonArray::fromStringList(users));
    return object;
}

inline QJsonObject makeQuit()
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("quit"));
    return object;
}

} // namespace chat

#endif // CHATPROTOCOL_H