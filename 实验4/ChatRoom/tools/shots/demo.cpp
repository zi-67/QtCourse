// 演示 / 截图 / 录屏驱动程序（不进入正式程序）
// 用法：ChatDemo.exe <截图目录> <演示数据目录> [--record <帧目录>]
//
// 说明：
//   * 同一个进程里启动 1 个服务器窗口和 3 个客户端窗口，它们之间是真实的
//     TCP 回环连接，广播、私聊、登录校验走的都是正式代码路径；
//   * 截图直接渲染控件本身（grab），不受屏幕上其他窗口遮挡影响；
//   * 录屏时把 4 个窗口拼成 2×2 画面，底部叠加当前步骤说明，帧序列交给 ffmpeg。

#include "chatstyle.h"
#include "clientwindow.h"
#include "serverwindow.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFont>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextStream>
#include <QThread>
#include <QTime>
#include <QTimer>

#include <functional>
#include <vector>

namespace {

QString g_shotDir;
QString g_dataDir;
QString g_frameDir;
QString g_logPath;
QString g_verifyPath;
QString g_caption;
int g_frameIndex = 0;
QTimer *g_frameTimer = nullptr;

ServerWindow *g_server = nullptr;
ClientWindow *g_clients[3] = {nullptr, nullptr, nullptr};

struct Step
{
    QString caption;
    std::function<void()> run;
};

std::vector<Step> g_steps;
size_t g_stepIndex = 0;

const int kWindowWidth = 1000;
const int kWindowHeight = 700;

void logLine(const QString &text)
{
    QFile file(g_logPath);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << text << '\n';
    }
}

void verifyLine(const QString &text)
{
    QFile file(g_verifyPath);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << text << '\n';
    }
}

void processUi(int ms = 120)
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, ms);
    QThread::msleep(static_cast<unsigned long>(ms));
    QCoreApplication::processEvents(QEventLoop::AllEvents, ms);
}

void shootWindow(QWidget *window, const QString &name)
{
    processUi(200);
    const QPixmap pixmap = window->grab();
    const QString path = QDir(g_shotDir).filePath(name);
    if (pixmap.isNull() || !pixmap.save(path)) {
        logLine(QStringLiteral("截图失败: %1").arg(path));
        return;
    }
    logLine(QStringLiteral("截图: %1 (%2x%3)").arg(name).arg(pixmap.width()).arg(pixmap.height()));
}

/// 把 4 个窗口拼成 2×2 的录屏画面，并加上底部字幕条
void captureFrame()
{
    if (g_frameDir.isEmpty())
        return;

    const int cellWidth = 640;
    const int cellHeight = 448;
    QPixmap canvas(cellWidth * 2, cellHeight * 2 + 48);
    canvas.fill(QColor(232, 232, 232));

    QWidget *windows[4] = {g_server, g_clients[0], g_clients[1], g_clients[2]};
    QPainter painter(&canvas);
    for (int i = 0; i < 4; ++i) {
        QWidget *window = windows[i];
        if (!window)
            continue;
        QPixmap pixmap = window->grab();
        if (pixmap.isNull())
            continue;
        pixmap.setDevicePixelRatio(1.0);
        pixmap = pixmap.scaled(cellWidth - 4, cellHeight - 4, Qt::KeepAspectRatio,
                               Qt::SmoothTransformation);
        const int x = (i % 2) * cellWidth + (cellWidth - pixmap.width()) / 2;
        const int y = (i / 2) * cellHeight + (cellHeight - pixmap.height()) / 2;
        painter.drawPixmap(x, y, pixmap);
    }

    const int barTop = cellHeight * 2;
    painter.fillRect(QRect(0, barTop, canvas.width(), 48), QColor(15, 27, 42, 235));
    painter.fillRect(QRect(0, barTop, 6, 48), QColor(64, 156, 255));
    painter.setPen(Qt::white);
    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPixelSize(24);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(24, barTop, canvas.width() - 48, 48),
                     Qt::AlignVCenter | Qt::AlignLeft, g_caption);
    painter.end();

    const QString path = QDir(g_frameDir).filePath(
        QStringLiteral("frame_%1.png").arg(g_frameIndex++, 5, 10, QLatin1Char('0')));
    canvas.save(path);
}

QString userListText(ClientWindow *window)
{
    const auto lists = window->findChildren<QListWidget *>();
    if (lists.isEmpty())
        return QString();
    QStringList users;
    QListWidget *list = lists.first();
    for (int i = 0; i < list->count(); ++i)
        users << list->item(i)->text();
    return users.join(QStringLiteral(","));
}

void recordUsers(const QString &tag, ClientWindow *window)
{
    verifyLine(QStringLiteral("[%1] %2 用户列表：%3")
                   .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")), tag,
                        userListText(window)));
}

void runNextStep();

void finishDemo()
{
    logLine(QStringLiteral("演示完成"));
    verifyLine(QStringLiteral("=== 演示结束 ==="));
    if (g_frameTimer)
        g_frameTimer->stop();
    captureFrame();
    QCoreApplication::quit();
}

void buildSteps();

void runNextStep()
{
    if (g_stepIndex >= g_steps.size()) {
        finishDemo();
        return;
    }
    const Step &step = g_steps.at(g_stepIndex);
    g_caption = step.caption;
    logLine(QStringLiteral("步骤 %1: %2").arg(g_stepIndex + 1).arg(step.caption));

    step.run();
    ++g_stepIndex;
    QTimer::singleShot(2600, runNextStep);
}

void buildSteps()
{
    // ① 启动服务器
    g_steps.push_back({QStringLiteral("① 启动服务器：监听 8888 端口，状态明确"), [] {
                           const bool ok = g_server->startServer(8888);
                           verifyLine(QStringLiteral("服务器启动：%1")
                                          .arg(ok ? QStringLiteral("成功") : QStringLiteral("失败")));
                           shootWindow(g_server, QStringLiteral("01_server_started.png"));
                       }});

    // ② 客户端登录页
    g_steps.push_back({QStringLiteral("② 客户端登录页：服务器地址、端口与昵称"), [] {
                           g_clients[0]->fillLogin(QStringLiteral("127.0.0.1"), 8888,
                                                   QStringLiteral("张三"));
                           shootWindow(g_clients[0], QStringLiteral("02_client_login.png"));
                       }});

    // ③ 客户端 A 登录
    g_steps.push_back({QStringLiteral("③ 张三 登录：服务器回送在线列表"), [] {
                           g_clients[0]->doConnect();
                           processUi(700);
                           recordUsers(QStringLiteral("张三登录后"), g_clients[0]);
                           shootWindow(g_clients[0], QStringLiteral("03_client_a_joined.png"));
                       }});

    // ④ 客户端 B 登录
    g_steps.push_back({QStringLiteral("④ 李四 登录：用户列表同步为 2 人"), [] {
                           g_clients[1]->fillLogin(QStringLiteral("127.0.0.1"), 8888,
                                                   QStringLiteral("李四"));
                           g_clients[1]->doConnect();
                           processUi(700);
                           recordUsers(QStringLiteral("李四登录后"), g_clients[0]);
                           shootWindow(g_clients[1], QStringLiteral("04_client_b_joined.png"));
                       }});

    // ⑤ 客户端 C 登录，三人同时在线
    g_steps.push_back({QStringLiteral("⑤ 王五 登录：3 个客户端同时在线"), [] {
                           g_clients[2]->fillLogin(QStringLiteral("127.0.0.1"), 8888,
                                                   QStringLiteral("王五"));
                           g_clients[2]->doConnect();
                           processUi(700);
                           recordUsers(QStringLiteral("王五登录后"), g_clients[0]);
                           shootWindow(g_clients[0], QStringLiteral("05_client_three_users.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑥ 服务器日志：3 个连接、线程池分配"), [] {
                           shootWindow(g_server, QStringLiteral("06_server_three_clients.png"));
                       }});

    // ⑦ 广播
    g_steps.push_back({QStringLiteral("⑦ 张三 广播：所有人都收到同一条消息"), [] {
                           g_clients[0]->sendMessage(
                               QStringLiteral("大家好，我是张三，欢迎来测试聊天室。"));
                           processUi(700);
                           shootWindow(g_clients[0], QStringLiteral("07_broadcast_sender.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑧ 王五 收到广播：消息不重不漏"), [] {
                           shootWindow(g_clients[2], QStringLiteral("08_broadcast_receiver.png"));
                       }});

    // ⑨ 私聊
    g_steps.push_back({QStringLiteral("⑨ 李四 私聊张三：只送达指定用户"), [] {
                           g_clients[1]->sendMessage(QStringLiteral("张三，下午三点开会。"),
                                                     QStringLiteral("张三"));
                           processUi(700);
                           shootWindow(g_clients[0], QStringLiteral("09_private_receiver.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑩ 私聊发送方回显：消息带 [私聊] 标记"), [] {
                           shootWindow(g_clients[1], QStringLiteral("10_private_sender.png"));
                       }});

    // ⑪ 正常退出
    g_steps.push_back({QStringLiteral("⑪ 王五 主动退出：其余客户端列表变 2 人"), [] {
                           g_clients[2]->leaveRoom();
                           processUi(800);
                           recordUsers(QStringLiteral("王五退出后"), g_clients[0]);
                           shootWindow(g_clients[0], QStringLiteral("11_after_leave.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑫ 服务器日志：正常退出与异常断开区分记录"), [] {
                           shootWindow(g_server, QStringLiteral("12_server_leave_log.png"));
                       }});

    // ⑬ 异常断开
    g_steps.push_back({QStringLiteral("⑬ 李四 异常断开（模拟进程被杀）：服务器不崩溃"), [] {
                           g_clients[1]->dropConnection();
                           processUi(900);
                           shootWindow(g_server, QStringLiteral("13_server_abnormal.png"));
                           recordUsers(QStringLiteral("异常断开后"), g_clients[0]);
                           shootWindow(g_clients[0], QStringLiteral("14_client_after_drop.png"));
                       }});

    // ⑭ 停止服务器
    g_steps.push_back({QStringLiteral("⑭ 停止服务器：在线清空，客户端收到断开提示"), [] {
                           g_server->stopServer();
                           processUi(900);
                           shootWindow(g_server, QStringLiteral("15_server_stopped.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑮ 客户端提示服务器已断开，可重新登录"), [] {
                           shootWindow(g_clients[0], QStringLiteral("16_client_server_down.png"));
                       }});

    // ⑯ 连接失败
    g_steps.push_back({QStringLiteral("⑯ 连接失败：目标端口无人监听，明确提示原因"), [] {
                           g_clients[0]->fillLogin(QStringLiteral("127.0.0.1"), 9999,
                                                   QStringLiteral("张三"));
                           g_clients[0]->doConnect();
                           for (int i = 0; i < 40; ++i) {      // 最多等 4 秒，等错误提示出现
                               processUi(100);
                               if (g_clients[0]->loginErrorVisible())
                                   break;
                           }
                           processUi(300);
                           shootWindow(g_clients[0], QStringLiteral("17_connect_failed.png"));
                       }});
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyleSheet(QString::fromUtf8(kChatStyle));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));

    const QStringList args = app.arguments();
    if (args.size() < 3) {
        qWarning("用法: ChatDemo <截图目录> <演示数据目录> [--record <帧目录>]");
        return 2;
    }
    g_shotDir = args.at(1);
    g_dataDir = args.at(2);
    for (int i = 3; i < args.size(); ++i) {
        if (args.at(i) == QStringLiteral("--record") && i + 1 < args.size())
            g_frameDir = args.at(++i);
    }

    QDir().mkpath(g_shotDir);
    QDir().mkpath(g_dataDir);
    if (!g_frameDir.isEmpty()) {
        QDir().mkpath(g_frameDir);
        QDir dir(g_frameDir);
        for (const QString &name : dir.entryList({QStringLiteral("frame_*.png")}, QDir::Files))
            dir.remove(name);
        g_frameIndex = 0;
    }

    g_logPath = QDir(g_shotDir).filePath(QStringLiteral("_shots.log"));
    g_verifyPath = QDir(g_dataDir).filePath(QStringLiteral("测试日志.txt"));
    QFile::remove(g_logPath);
    QFile::remove(g_verifyPath);
    logLine(QStringLiteral("=== 演示开始 %1 ===")
                .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
    verifyLine(QStringLiteral("实验四 多客户端与异常场景测试日志"));
    verifyLine(QStringLiteral("生成时间：%1")
                   .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));

    auto *server = new ServerWindow;
    g_server = server;
    server->resize(kWindowWidth, kWindowHeight);
    server->move(0, 0);
    server->show();

    for (int i = 0; i < 3; ++i) {
        auto *client = new ClientWindow;
        g_clients[i] = client;
        client->resize(kWindowWidth, kWindowHeight);
        client->move(40 * (i + 1), 30 * (i + 1));
        client->show();
    }
    processUi(600);

    if (!g_frameDir.isEmpty()) {
        g_frameTimer = new QTimer(&app);
        g_frameTimer->setInterval(100);
        QObject::connect(g_frameTimer, &QTimer::timeout, captureFrame);
        g_frameTimer->start();
    }

    buildSteps();
    QTimer::singleShot(400, runNextStep);
    return app.exec();
}