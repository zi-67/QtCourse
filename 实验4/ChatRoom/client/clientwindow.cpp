#include "clientwindow.h"

#include "chatclient.h"

#include <QCheckBox>
#include <QColor>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTextBrowser>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("聊天室客户端 — 刘梓敬 2024414290421"));
    resize(1000, 700);

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("loginStack"));
    setCentralWidget(m_stack);

    // ================= 登录页 =================
    auto *loginPage = new QWidget;
    loginPage->setObjectName(QStringLiteral("page"));
    auto *loginRoot = new QVBoxLayout(loginPage);
    loginRoot->addStretch();

    auto *card = new QFrame(loginPage);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setFixedWidth(430);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 26, 28, 26);
    cardLayout->setSpacing(10);

    auto *cardTitle = new QLabel(QStringLiteral("多用户聊天室"), card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    cardTitle->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(cardTitle);

    auto *cardSub = new QLabel(QStringLiteral("QTcpServer / QTcpSocket · 线程池 · JSON 报文"), card);
    cardSub->setObjectName(QStringLiteral("hint"));
    cardSub->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(cardSub);
    cardLayout->addSpacing(12);

    auto *form = new QGridLayout;
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(10);

    form->addWidget(new QLabel(QStringLiteral("服务器地址"), card), 0, 0);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), card);
    form->addWidget(m_hostEdit, 0, 1);

    form->addWidget(new QLabel(QStringLiteral("端口"), card), 1, 0);
    m_portBox = new QSpinBox(card);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    form->addWidget(m_portBox, 1, 1);

    form->addWidget(new QLabel(QStringLiteral("昵称"), card), 2, 0);
    m_nickEdit = new QLineEdit(card);
    m_nickEdit->setPlaceholderText(QStringLiteral("例如：张三"));
    form->addWidget(m_nickEdit, 2, 1);
    cardLayout->addLayout(form);

    m_loginError = new QLabel(card);
    m_loginError->setObjectName(QStringLiteral("error"));
    m_loginError->setWordWrap(true);
    m_loginError->hide();
    cardLayout->addWidget(m_loginError);

    m_connectButton = new QPushButton(QStringLiteral("连接并进入聊天室"), card);
    m_connectButton->setProperty("role", QStringLiteral("primary"));
    cardLayout->addWidget(m_connectButton);

    auto *hint = new QLabel(QStringLiteral("提示：先启动服务器，再用不同昵称登录多个客户端。"), card);
    hint->setObjectName(QStringLiteral("hint"));
    hint->setWordWrap(true);
    cardLayout->addWidget(hint);

    auto *center = new QHBoxLayout;
    center->addStretch();
    center->addWidget(card);
    center->addStretch();
    loginRoot->addLayout(center);
    loginRoot->addStretch();

    // ================= 聊天页 =================
    auto *chatPage = new QWidget;
    chatPage->setObjectName(QStringLiteral("page"));
    auto *chatRoot = new QVBoxLayout(chatPage);
    chatRoot->setContentsMargins(16, 14, 16, 12);
    chatRoot->setSpacing(10);

    auto *header = new QHBoxLayout;
    m_title = new QLabel(QStringLiteral("聊天室"), chatPage);
    m_title->setObjectName(QStringLiteral("title"));
    header->addWidget(m_title);
    header->addStretch();
    m_status = new QLabel(QStringLiteral("○ 未连接"), chatPage);
    m_status->setObjectName(QStringLiteral("statusIdle"));
    header->addWidget(m_status);
    chatRoot->addLayout(header);

    auto *body = new QHBoxLayout;
    body->setSpacing(12);

    m_view = new QTextBrowser(chatPage);
    m_view->setOpenLinks(false);
    body->addWidget(m_view, 1);

    auto *right = new QVBoxLayout;
    right->setSpacing(6);
    m_userCount = new QLabel(QStringLiteral("在线用户（0）"), chatPage);
    m_userCount->setObjectName(QStringLiteral("count"));
    right->addWidget(m_userCount);
    m_userList = new QListWidget(chatPage);
    m_userList->setFixedWidth(170);
    right->addWidget(m_userList, 1);
    body->addLayout(right);

    chatRoot->addLayout(body, 1);

    auto *bottom = new QHBoxLayout;
    bottom->setSpacing(8);
    m_input = new QLineEdit(chatPage);
    m_input->setPlaceholderText(QStringLiteral("输入消息，按回车或点“发送”"));
    bottom->addWidget(m_input, 1);
    m_privateBox = new QCheckBox(QStringLiteral("仅私聊选中用户"), chatPage);
    bottom->addWidget(m_privateBox);
    m_sendButton = new QPushButton(QStringLiteral("发送"), chatPage);
    m_sendButton->setProperty("role", QStringLiteral("primary"));
    m_sendButton->setFixedWidth(90);
    bottom->addWidget(m_sendButton);
    m_leaveButton = new QPushButton(QStringLiteral("退出"), chatPage);
    m_leaveButton->setFixedWidth(90);
    bottom->addWidget(m_leaveButton);
    chatRoot->addLayout(bottom);

    m_stack->addWidget(loginPage);
    m_stack->addWidget(chatPage);

    statusBar()->showMessage(QStringLiteral("未连接服务器"));

    m_client = new ChatClient(this);
    connect(m_client, &ChatClient::connected, this, &ClientWindow::onConnected);
    connect(m_client, &ChatClient::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_client, &ChatClient::frameReceived, this, &ClientWindow::onFrame);
    connect(m_client, &ChatClient::errorOccurred, this, &ClientWindow::onError);
    connect(m_connectButton, &QPushButton::clicked, this, [this] { doConnect(); });
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::onSendClicked);
    connect(m_input, &QLineEdit::returnPressed, this, &ClientWindow::onSendClicked);
    connect(m_leaveButton, &QPushButton::clicked, this, &ClientWindow::onLeaveClicked);
}

// ---------------- 对外入口 ----------------

void ClientWindow::fillLogin(const QString &host, quint16 port, const QString &nickname)
{
    m_hostEdit->setText(host);
    m_portBox->setValue(port);
    m_nickEdit->setText(nickname);
}

bool ClientWindow::doConnect()
{
    const QString nickname = m_nickEdit->text().trimmed();
    if (nickname.isEmpty()) {
        m_loginError->setText(QStringLiteral("请先填写昵称"));
        m_loginError->show();
        return false;
    }
    m_loginError->hide();
    m_nickname = nickname;
    m_connectButton->setEnabled(false);
    m_connectButton->setText(QStringLiteral("正在连接…"));
    m_client->connectToServer(m_hostEdit->text().trimmed(),
                              static_cast<quint16>(m_portBox->value()));
    return true;
}

void ClientWindow::sendMessage(const QString &text, const QString &to)
{
    const QString body = text.trimmed();
    if (body.isEmpty())
        return;
    QString target = to;
    if (target.isEmpty() && m_privateBox->isChecked() && m_userList->currentItem()) {
        target = m_userList->currentItem()->data(Qt::UserRole).toString();
        if (target == m_nickname)
            target.clear();
    }
    if (target.isEmpty())
        m_client->send(chat::makeChat(body));
    else
        m_client->send(chat::makePrivate(target, body));
    m_input->clear();
}

void ClientWindow::leaveRoom()
{
    m_leaving = true;
    if (m_client->isConnected())
        m_client->send(chat::makeQuit());
    m_client->disconnectFromServer();
    switchToLogin(QString());
    m_leaving = false;
}

void ClientWindow::dropConnection()
{
    // 直接用 abort 模拟进程被杀：不发 quit，服务端只能从读写出错发现
    m_leaving = true;
    m_client->killSocket();
    switchToLogin(QString());
    m_leaving = false;
}

bool ClientWindow::loginErrorVisible() const
{
    return m_loginError->isVisible();
}

// ---------------- 事件处理 ----------------

void ClientWindow::onConnected()
{
    m_client->send(chat::makeLogin(m_nickname));
    statusBar()->showMessage(QStringLiteral("已连接 %1，正在登录…").arg(m_client->peerText()));
}

void ClientWindow::onDisconnected(const QString &reason)
{
    if (m_stack->currentIndex() == 0)
        return;
    if (m_leaving) {
        switchToLogin(QString());
        return;
    }
    appendLine(QStringLiteral("<span style='color:#c62828'>[系统] %1</span>").arg(reason));
    setStatus(QStringLiteral("✕ 已断开"), "statusBad");
    m_sendButton->setEnabled(false);
    switchToLogin(reason);
}

void ClientWindow::onError(const QString &text)
{
    if (m_stack->currentIndex() == 0) {
        m_loginError->setText(QStringLiteral("连接失败：%1").arg(text));
        m_loginError->show();
        m_connectButton->setEnabled(true);
        m_connectButton->setText(QStringLiteral("连接并进入聊天室"));
        setStatus(QStringLiteral("✕ 连接失败"), "statusBad");
        statusBar()->showMessage(QStringLiteral("连接失败：%1").arg(text));
        return;
    }
    appendLine(QStringLiteral("<span style='color:#c62828'>[系统] %1</span>").arg(text));
    statusBar()->showMessage(text);
}

void ClientWindow::onFrame(const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("login_ok")) {
        m_nickname = object.value(QStringLiteral("name")).toString();
        m_stack->setCurrentIndex(1);
        m_title->setText(QStringLiteral("聊天室 · %1").arg(m_nickname));
        setStatus(QStringLiteral("● 已连接 %1").arg(m_client->peerText()), "statusOk");
        m_connectButton->setEnabled(true);
        m_connectButton->setText(QStringLiteral("连接并进入聊天室"));
        m_sendButton->setEnabled(true);
        m_view->clear();
        m_input->setFocus();
        const QStringList users = [&] {
            QStringList list;
            for (const QJsonValue &value : object.value(QStringLiteral("users")).toArray())
                list << value.toString();
            return list;
        }();
        updateUsers(users);
        appendLine(QStringLiteral("<span style='color:#808080'>[系统] 登录成功，欢迎 %1</span>")
                       .arg(m_nickname));
        statusBar()->showMessage(QStringLiteral("已进入聊天室，当前在线 %1 人").arg(users.size()));
        return;
    }

    if (type == QLatin1String("login_fail")) {
        const QString reason = object.value(QStringLiteral("reason")).toString();
        m_loginError->setText(QStringLiteral("登录失败：%1").arg(reason));
        m_loginError->show();
        m_connectButton->setEnabled(true);
        m_connectButton->setText(QStringLiteral("连接并进入聊天室"));
        m_client->disconnectFromServer();
        statusBar()->showMessage(QStringLiteral("登录失败：%1").arg(reason));
        return;
    }

    if (type == QLatin1String("userlist")) {
        QStringList users;
        for (const QJsonValue &value : object.value(QStringLiteral("users")).toArray())
            users << value.toString();
        updateUsers(users);
        statusBar()->showMessage(QStringLiteral("在线 %1 人").arg(users.size()));
        return;
    }

    if (type == QLatin1String("system")) {
        appendLine(QStringLiteral("<span style='color:#808080'>[%1] %2</span>")
                       .arg(object.value(QStringLiteral("time")).toString(),
                            object.value(QStringLiteral("text")).toString().toHtmlEscaped()));
        return;
    }

    if (type == QLatin1String("chat")) {
        const QString from = object.value(QStringLiteral("from")).toString();
        const QString text = object.value(QStringLiteral("text")).toString().toHtmlEscaped();
        const QString time = object.value(QStringLiteral("time")).toString();
        const QString color = (from == m_nickname) ? QStringLiteral("#1a3f66")
                                                    : QStringLiteral("#2b6cb0");
        appendLine(QStringLiteral("<span style='color:#9a9a9a'>%1</span> "
                                  "<b style='color:%2'>%3</b>：%4")
                       .arg(time, color, from.toHtmlEscaped(), text));
        return;
    }

    if (type == QLatin1String("private")) {
        const QString from = object.value(QStringLiteral("from")).toString();
        const QString to = object.value(QStringLiteral("to")).toString();
        const QString text = object.value(QStringLiteral("text")).toString().toHtmlEscaped();
        const QString time = object.value(QStringLiteral("time")).toString();
        if (from == m_nickname) {
            appendLine(QStringLiteral("<span style='color:#9a9a9a'>%1</span> "
                                      "<span style='color:#7a5c00'>[私聊 → %2] %3</span>")
                           .arg(time, to.toHtmlEscaped(), text));
        } else {
            appendLine(QStringLiteral("<span style='color:#9a9a9a'>%1</span> "
                                      "<span style='color:#7a5c00'>[私聊] %2：%3</span>")
                           .arg(time, from.toHtmlEscaped(), text));
        }
        return;
    }
}

void ClientWindow::onSendClicked()
{
    sendMessage(m_input->text());
}

void ClientWindow::onLeaveClicked()
{
    leaveRoom();
}

// ---------------- 辅助 ----------------

void ClientWindow::setStatus(const QString &text, const char *state)
{
    m_status->setText(text);
    m_status->setObjectName(QString::fromLatin1(state));
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
}

void ClientWindow::appendLine(const QString &html)
{
    m_view->append(html);
}

void ClientWindow::updateUsers(const QStringList &users)
{
    m_users = users;
    m_userList->clear();
    for (const QString &name : users) {
        auto *item = new QListWidgetItem(name == m_nickname ? name + QStringLiteral(" *") : name,
                                         m_userList);
        item->setData(Qt::UserRole, name);
        if (name == m_nickname)
            item->setForeground(QColor(QStringLiteral("#1a3f66")));
    }
    m_userCount->setText(QStringLiteral("在线用户（%1）").arg(users.size()));
}

void ClientWindow::switchToLogin(const QString &errorText)
{
    m_stack->setCurrentIndex(0);
    m_connectButton->setEnabled(true);
    m_connectButton->setText(QStringLiteral("连接并进入聊天室"));
    if (errorText.isEmpty()) {
        m_loginError->hide();
        setStatus(QStringLiteral("○ 未连接"), "statusIdle");
        statusBar()->showMessage(QStringLiteral("已退出聊天室"));
    } else {
        m_loginError->setText(QStringLiteral("%1，可修改昵称后重新连接。").arg(errorText));
        m_loginError->show();
        statusBar()->showMessage(errorText);
    }
    m_users.clear();
    m_userList->clear();
    m_userCount->setText(QStringLiteral("在线用户（0）"));
}