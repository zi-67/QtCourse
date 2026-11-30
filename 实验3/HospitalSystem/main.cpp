#include "apptheme.h"
#include "mainwindow.h"

#include <QApplication>
#include <QFont>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("医院诊疗信息管理系统"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_64.png")));
    app.setStyleSheet(QString::fromUtf8(kAppStyleSheet));

    QFont font(QStringLiteral("Microsoft YaHei UI"), 10);
    app.setFont(font);

    MainWindow window;
    window.show();
    return app.exec();
}
