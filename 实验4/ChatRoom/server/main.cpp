#include "chatstyle.h"
#include "serverwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("聊天室服务器"));
    app.setStyleSheet(QString::fromUtf8(kChatStyle));

    ServerWindow window;
    window.show();
    return app.exec();
}