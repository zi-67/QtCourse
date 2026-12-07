#include "serverwindow.h"

#include "chatserver.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
#include <QTime>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("聊天室服务器 — 刘梓敬 2024414290421"));
    resize(1000, 700);

    auto *page = new QWidget(this);
    page->setObjectName(QStringLiteral("page"));
    setCentralWidget(page);

    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 14, 16, 12);
    root->setSpacing(10);

    // ---- 顶部：标题 + 端口 + 启停 ----
    auto *header = new QHBoxLayout;
    header->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("聊天室服务器"), page);
    title->setObjectName(QStringLiteral("title"));
    header->addWidget(title);

    m_status = new QLabel(QStringLiteral("○ 未启动"), page);
    m_status->setObjectName(QStringLiteral("statusIdle"));
    header->addWidget(m_status);
    header->addStretch();

    header->addWidget(new QLabel(QStringLiteral("监听端口"), page));
    m_portBox = new QSpinBox(page);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    m_portBox->setFixedWidth(96);
    header->addWidget(m_portBox);

    m_toggleButton = new QPushButton(QStringLiteral("启动服务器"), page);
    m_toggleButton->setProperty("role", QStringLiteral("primary"));
    m_toggleButton->setFixedWidth(120);
    header->addWidget(m_toggleButton);

    root->addLayout(header);

    auto *sub = new QLabel(QStringLiteral("每个客户端连接由线程池中的一个工作线程独占处理，"
                                          "广播与用户列表由主线程统一维护。"), page);
    sub->setObjectName(QStringLiteral("sub"));
    root->addWidget(sub);

    // ---- 主体：在线用户 + 日志 ----
    auto *body = new QHBoxLayout;
    body->setSpacing(12);

    auto *left = new QVBoxLayout;
    left->setSpacing(6);
    m_userCount = new QLabel(QStringLiteral("在线用户（0）"), page);
    m_userCount->setObjectName(QStringLiteral("count"));
    left->addWidget(m_userCount);

    m_userList = new QListWidget(page);
    m_userList->setFixedWidth(200);
    m_userList->setFocusPolicy(Qt::NoFocus);
    left->addWidget(m_userList, 1);
    body->addLayout(left);

    auto *right = new QVBoxLayout;
    right->setSpacing(6);
    auto *logTitle = new QLabel(QStringLiteral("服务器日志"), page);
    logTitle->setObjectName(QStringLiteral("count"));
    right->addWidget(logTitle);

    m_log = new QPlainTextEdit(page);
    m_log->setObjectName(QStringLiteral("logView"));
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(2000);
    right->addWidget(m_log, 1);
    body->addLayout(right, 1);

    root->addLayout(body, 1);

    statusBar()->showMessage(QStringLiteral("提示：先启动服务器，再用客户端连接 127.0.0.1:8888"));

    m_server = new ChatServer(this);
    connect(m_server, &ChatServer::logMessage, this, &ServerWindow::onLogMessage);
    connect(m_server, &ChatServer::usersChanged, this, &ServerWindow::onUsersChanged);
    connect(m_server, &ChatServer::runningChanged, this, &ServerWindow::onRunningChanged);
    connect(m_toggleButton, &QPushButton::clicked, this, &ServerWindow::onToggleServer);
}

bool ServerWindow::startServer(quint16 port)
{
    if (m_running)
        return true;
    m_portBox->setValue(port);
    QString error;
    if (!m_server->start(port, &error)) {
        setStatus(QStringLiteral("✕ 启动失败"), "statusBad");
        onLogMessage(QStringLiteral("启动失败：%1").arg(error));
        statusBar()->showMessage(QStringLiteral("启动失败：%1").arg(error));
        return false;
    }
    return true;
}

void ServerWindow::stopServer()
{
    if (!m_running)
        return;
    m_server->stop();
}

void ServerWindow::onToggleServer()
{
    if (m_running)
        stopServer();
    else
        startServer(static_cast<quint16>(m_portBox->value()));
}

void ServerWindow::onRunningChanged(bool running)
{
    m_running = running;
    m_portBox->setEnabled(!running);
    m_toggleButton->setText(running ? QStringLiteral("停止服务器")
                                    : QStringLiteral("启动服务器"));
    if (running) {
        setStatus(QStringLiteral("● 监听中 · 端口 %1").arg(m_server->port()), "statusOk");
        statusBar()->showMessage(QStringLiteral("服务器已启动，等待客户端连接"));
    } else {
        setStatus(QStringLiteral("○ 已停止"), "statusIdle");
        statusBar()->showMessage(QStringLiteral("服务器已停止"));
    }
}

void ServerWindow::onLogMessage(const QString &text)
{
    m_log->appendPlainText(QStringLiteral("[%1] %2")
                               .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")), text));
}

void ServerWindow::onUsersChanged(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
    m_userCount->setText(QStringLiteral("在线用户（%1）").arg(users.size()));
    if (m_running)
        statusBar()->showMessage(QStringLiteral("监听端口 %1 · 当前在线 %2 人")
                                     .arg(m_server->port())
                                     .arg(users.size()));
}

void ServerWindow::setStatus(const QString &text, const char *state)
{
    m_status->setText(text);
    m_status->setObjectName(QString::fromLatin1(state));
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
}