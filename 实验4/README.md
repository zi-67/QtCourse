# 实验4 多线程程序设计 —— 多用户聊天室

《Qt 应用程序开发》实验4作业。用 QTcpServer / QTcpSocket 实现一个 C/S 架构的聊天室，
服务器端用线程池为每个连接分配工作线程，套接字的读写不占用主线程。

## 目录结构

```
ChatRoom/
├─ chatroom.pro          subdirs 工程
├─ common/
│  ├─ chatprotocol.h     长度前缀封包、粘包处理、JSON 消息构造
│  └─ chatstyle.h        极简 QSS（白底、细边框、单一强调色）
├─ server/               服务器：监听、线程池、广播、私聊转发、日志
│  ├─ chatserver.*       ChatServer + 重写 incomingConnection 的 PoolServer
│  ├─ clientworker.*     一个连接一个工作线程，独占套接字收发
│  └─ serverwindow.*     服务器界面
├─ client/               客户端：登录页 + 聊天页
│  ├─ chatclient.*       非阻塞 QTcpSocket、断线与 5 秒超时处理
│  └─ clientwindow.*     登录 / 聊天界面
└─ tools/shots/          演示程序，用于批量截图与录屏
```

## 编译

```bash
# 以 Qt 6.7.2 + MinGW 为例
cd ChatRoom && mkdir build && cd build
qmake ..\chatroom.pro
mingw32-make -j8          # 得到 server/release/chatserver.exe 与 client/release/chatclient.exe
```

## 运行

1. 先启动 `chatserver.exe`，默认监听 8888 端口，点“启动服务器”；
2. 再启动任意多个 `chatclient.exe`，填地址 127.0.0.1、端口 8888、昵称（不能重复）后连接；
3. 输入框直接发送为广播；勾选“仅私聊选中用户”并在右侧列表选中某人后发送为私聊。

## 通信协议

TCP 上先发 4 字节大端长度，再发 UTF-8 JSON。消息类型：`login` / `login_ok` / `login_fail` /
`chat`（上传与广播两种）/ `private`（上传与投递两种）/ `system` / `userlist` / `quit`。

## 线程模型

- 工作线程：`ClientWorker::run()` 内 `setSocketDescriptor()` 接管描述符，读、写、`waitForReadyRead`
  都只在这个线程发生，并负责按长度前缀拆包；
- 服务器主线程：只维护“连接编号 → 昵称”与广播逻辑，发送时 `postMessage()` 把报文放进加锁队列，
  不直接访问套接字；
- 跨线程：工作线程用 `QueuedConnection` 把收到的报文回投主线程 `handleFrame()`。

## 测试

`实验4测试视频.mp4` 演示了 1 个服务器 + 3 个客户端的完整流程，包含广播、私聊、主动退出、
异常断开、停止服务器、连接失败等场景；`screenshots/` 是对应的 17 张运行截图，
`演示数据/测试日志.txt` 记录了每一步之后的在线用户列表。