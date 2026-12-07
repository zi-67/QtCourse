#include "chatstyle.h"
#include "clientwindow.h"

#include <QApplication>
#include <QHostAddress>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("聊天室客户端"));
    app.setStyleSheet(QString::fromUtf8(kChatStyle));

    ClientWindow window;
    window.show();
    return app.exec();
}