// 演示 / 截图 / 录屏驱动程序（不进入正式程序）
// 用法：HospitalSystemShots.exe <截图目录> <演示数据目录> [--record <帧目录>] [--dbfail]
//
// 说明：
//   * 通过主窗口的公开接口、QAction 与真实控件触发操作，与手工点击走同一套代码路径；
//   * 模态对话框用 QTimer::singleShot 在嵌套事件循环中填表、截图并关闭；
//   * 录屏时每 100ms 抓取一次窗口画面，底部叠加当前步骤说明，帧序列交由 ffmpeg 编码。

#include "apptheme.h"
#include "database.h"
#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFont>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <QtTest/QTest>

#include <functional>
#include <vector>

namespace {

QString g_shotDir;
QString g_dataDir;
QString g_frameDir;
QString g_logPath;
QString g_verifyPath;
MainWindow *g_window = nullptr;
QString g_caption;
int g_frameIndex = 0;
QTimer *g_frameTimer = nullptr;

struct Step
{
    QString caption;
    std::function<void()> run;
};

std::vector<Step> g_steps;
size_t g_stepIndex = 0;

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

QRect appFrameRect()
{
    QRect rect = g_window->frameGeometry();
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget *widget : widgets) {
        if (widget == g_window || !widget->isVisible())
            continue;
        if (widget->windowType() == Qt::ToolTip)
            continue;
        if (widget->parentWidget())
            rect = rect.united(widget->frameGeometry());
    }
    return rect;
}

QPixmap grabRect(const QRect &rect)
{
    return g_window->screen()->grabWindow(0, rect.x(), rect.y(), rect.width(), rect.height());
}

// 直接渲染控件本身，不依赖屏幕上是否被其他窗口遮挡：
// 主窗口 grab 一次，若有模态对话框（提示框、输入框）则叠加到中央。
QPixmap renderApp()
{
    QPixmap pixmap = g_window->grab();
    if (pixmap.isNull())
        return pixmap;

    QWidget *modal = QApplication::activeModalWidget();
    if (modal && modal != g_window && modal->isVisible()) {
        const QPixmap dialog = modal->grab();
        if (!dialog.isNull()) {
            QPainter painter(&pixmap);
            painter.fillRect(pixmap.rect(), QColor(0, 0, 0, 26));
            const QPoint topLeft((pixmap.width() - dialog.width()) / 2,
                                 (pixmap.height() - dialog.height()) / 2);
            painter.drawPixmap(topLeft, dialog);
            painter.setPen(QColor(150, 150, 150));
            painter.drawRect(QRect(topLeft.x() - 1, topLeft.y() - 1,
                                   dialog.width() + 1, dialog.height() + 1));
            painter.end();
        }
    }
    return pixmap;
}

// 点击确认框里的“接受”按钮（中文自定义按钮或标准 Yes/OK）
void clickAccept(QMessageBox *box)
{
    if (!box)
        return;
    const QStringList accept = {QStringLiteral("确定"), QStringLiteral("OK"), QStringLiteral("Yes")};
    for (QAbstractButton *button : box->buttons()) {
        if (accept.contains(button->text())) {
            button->click();
            return;
        }
    }
    for (QAbstractButton *button : box->buttons()) {
        if (box->buttonRole(button) == QMessageBox::AcceptRole) {
            button->click();
            return;
        }
    }
}

void processUi(int ms = 120)
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, ms);
    QThread::msleep(static_cast<unsigned long>(ms));
    QCoreApplication::processEvents(QEventLoop::AllEvents, ms);
}

void shoot(const QString &name)
{
    processUi(280);
    const QPixmap pixmap = renderApp();
    const QString path = QDir(g_shotDir).filePath(name);
    if (pixmap.isNull() || !pixmap.save(path)) {
        logLine(QStringLiteral("截图失败: %1").arg(path));
        return;
    }
    logLine(QStringLiteral("截图: %1 (%2x%3)").arg(name).arg(pixmap.width()).arg(pixmap.height()));
}

void captureFrame()
{
    if (g_frameDir.isEmpty())
        return;
    QPixmap pixmap = renderApp();
    if (pixmap.isNull())
        return;

    // 高分屏下 grab 到的 pixmap 带 devicePixelRatio=2，绘制前统一成像素坐标，
    // 否则字幕条会画到画面之外。
    const qreal dpr = pixmap.devicePixelRatio();
    pixmap.setDevicePixelRatio(1.0);

    QPainter painter(&pixmap);
    const int barHeight = int(56 * dpr);
    painter.fillRect(QRect(0, pixmap.height() - barHeight, pixmap.width(), barHeight),
                     QColor(15, 27, 42, 232));
    painter.setPen(QColor(120, 180, 250));
    painter.fillRect(QRect(0, pixmap.height() - barHeight, int(6 * dpr), barHeight),
                     QColor(64, 156, 255));
    painter.setPen(Qt::white);
    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPixelSize(int(26 * dpr));
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(int(24 * dpr), pixmap.height() - barHeight,
                           pixmap.width() - int(48 * dpr), barHeight),
                     Qt::AlignVCenter | Qt::AlignLeft, g_caption);
    painter.end();

    const QString path = QDir(g_frameDir).filePath(
        QStringLiteral("frame_%1.png").arg(g_frameIndex++, 5, 10, QLatin1Char('0')));
    pixmap.save(path);
}

template <typename T>
T *find(const char *name)
{
    return g_window->findChild<T *>(QString::fromLatin1(name));
}

void setText(const char *name, const QString &text)
{
    if (auto *edit = find<QLineEdit>(name))
        edit->setText(text);
}

void trigger(const char *name)
{
    if (auto *action = find<QAction>(name))
        action->trigger();
    else
        logLine(QStringLiteral("找不到动作: %1").arg(QString::fromLatin1(name)));
}

void click(const char *name)
{
    if (auto *button = find<QPushButton>(name))
        button->click();
    else
        logLine(QStringLiteral("找不到按钮: %1").arg(QString::fromLatin1(name)));
}

void gotoPage(int index)
{
    if (auto *nav = find<QListWidget>("nav"))
        nav->setCurrentRow(index);
    processUi(260);
}

QDialog *activeDialog()
{
    return qobject_cast<QDialog *>(QApplication::activeModalWidget());
}

/// 在 300ms 后对当前模态对话框执行动作（填表、截图、关闭）
void afterDialogOpens(std::function<void(QDialog *)> action, int delay = 320)
{
    QTimer::singleShot(delay, [action]() {
        QDialog *dialog = activeDialog();
        if (!dialog) {
            logLine(QStringLiteral("未找到模态对话框"));
            return;
        }
        action(dialog);
    });
}

void fillPatientDialog(QDialog *dialog, const QString &name, const QString &card,
                       const QString &mobile, int sexIndex = 0)
{
    if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("nameEdit")))
        edit->setText(name);
    if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("cardEdit")))
        edit->setText(card);
    if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("mobileEdit")))
        edit->setText(mobile);
    if (auto *combo = dialog->findChild<QComboBox *>(QStringLiteral("sexCombo")))
        combo->setCurrentIndex(sexIndex);
}

void clickDialogButton(QDialog *dialog, const char *name)
{
    if (auto *button = dialog->findChild<QPushButton *>(QString::fromLatin1(name)))
        button->click();
}

QString scalar(const QString &sql)
{
    QSqlQuery query(Database::instance().db());
    if (query.exec(sql) && query.next())
        return query.value(0).toString();
    return QStringLiteral("<查询失败>");
}

void verifySnapshot(const QString &stage)
{
    const QString patients = scalar(QStringLiteral("SELECT COUNT(*) FROM patients"));
    const QString doctors = scalar(QStringLiteral("SELECT COUNT(*) FROM doctors"));
    const QString logs = scalar(QStringLiteral("SELECT COUNT(*) FROM logs"));
    const QString line = QStringLiteral("[%1] 患者=%2 医生=%3 日志=%4")
                             .arg(stage, patients, doctors, logs);
    logLine(line);
    verifyLine(line);
}

void finishDemo()
{
    g_caption = QStringLiteral("演示结束");
    processUi(400);
    captureFrame();
    if (g_frameTimer)
        g_frameTimer->stop();
    logLine(QStringLiteral("完成，共 %1 帧").arg(g_frameIndex));
    QCoreApplication::quit();
}

void runNextStep()
{
    if (g_stepIndex >= g_steps.size()) {
        finishDemo();
        return;
    }
    const Step &step = g_steps.at(g_stepIndex);
    g_caption = step.caption;
    logLine(QStringLiteral("步骤 %1: %2").arg(g_stepIndex + 1).arg(step.caption));

    // 看门狗：若某一步的模态窗口长时间没有按预期关闭，截图并强制关闭，避免演示卡死
    const size_t token = g_stepIndex;
    QTimer::singleShot(9000, [token]() {
        if (token != g_stepIndex)
            return;
        QWidget *modal = QApplication::activeModalWidget();
        if (!modal)
            return;
        logLine(QStringLiteral("步骤 %1 超时，自动关闭对话框：%2")
                    .arg(token + 1)
                    .arg(g_caption));
        shoot(QStringLiteral("timeout_%1.png").arg(token + 1));
        if (auto *box = qobject_cast<QMessageBox *>(modal))
            box->close();
        else if (auto *dialog = qobject_cast<QDialog *>(modal))
            dialog->reject();
    });

    step.run();
    ++g_stepIndex;
    QTimer::singleShot(3200, runNextStep);
}

void buildSteps()
{
    // 1. 登录页
    g_steps.push_back({QStringLiteral("① 启动：登录页（含学号姓名与数据库状态）"), [] {
                           shoot(QStringLiteral("01_login_page.png"));
                       }});

    // 2. 用户名不存在
    g_steps.push_back({QStringLiteral("② 登录检测：输入不存在的用户名"), [] {
                           setText("userEdit", QStringLiteral("admin01"));
                           setText("passwordEdit", QStringLiteral("123456"));
                           click("loginButton");
                           processUi(320);
                           shoot(QStringLiteral("02_login_error_username.png"));
                       }});

    // 3. 密码错误
    g_steps.push_back({QStringLiteral("③ 登录检测：用户名正确、密码错误"), [] {
                           setText("userEdit", QStringLiteral("admin"));
                           setText("passwordEdit", QStringLiteral("wrong123"));
                           click("loginButton");
                           processUi(320);
                           shoot(QStringLiteral("03_login_error_password.png"));
                       }});

    // 4. 正确登录
    g_steps.push_back({QStringLiteral("④ 正确凭据登录：进入患者管理主界面"), [] {
                           setText("userEdit", QStringLiteral("admin"));
                           setText("passwordEdit", QStringLiteral("admin123"));
                           click("loginButton");
                           processUi(600);
                           shoot(QStringLiteral("04_patients_main.png"));
                           verifySnapshot(QStringLiteral("登录后"));
                       }});

    // 5. 查询命中
    g_steps.push_back({QStringLiteral("⑤ 关键字查询：“陈”命中 1 条记录"), [] {
                           setText("searchEdit", QStringLiteral("陈"));
                           trigger("actSearchPatient");
                           processUi(380);
                           shoot(QStringLiteral("05_search_result.png"));
                       }});

    // 6. 查询无结果
    g_steps.push_back({QStringLiteral("⑥ 查询无结果：列表清空并给出空状态提示"), [] {
                           setText("searchEdit", QStringLiteral("不存在的患者"));
                           trigger("actSearchPatient");
                           processUi(380);
                           shoot(QStringLiteral("06_search_empty.png"));
                           trigger("actResetPatient");
                           processUi(320);
                       }});

    // 7. 新增：缺少姓名
    g_steps.push_back({QStringLiteral("⑦ 新增校验：姓名为空时禁止保存"), [] {
                           afterDialogOpens([](QDialog *dialog) {
                               fillPatientDialog(dialog, QString(), QStringLiteral("441900199508123451"),
                                                 QStringLiteral("13800138099"));
                               clickDialogButton(dialog, "saveButton");
                               processUi(260);
                               shoot(QStringLiteral("07_add_validation.png"));
                               dialog->reject();
                           });
                           trigger("actAddPatient");
                           processUi(360);
                       }});

    // 8. 新增：身份证重复
    g_steps.push_back({QStringLiteral("⑧ 新增校验：身份证号与已有患者重复"), [] {
                           afterDialogOpens([](QDialog *dialog) {
                               fillPatientDialog(dialog, QStringLiteral("李文博"),
                                                 QStringLiteral("441900198503125518"),
                                                 QStringLiteral("13800138099"));
                               clickDialogButton(dialog, "saveButton");
                               processUi(260);
                               shoot(QStringLiteral("08_add_duplicate.png"));
                               dialog->reject();
                           });
                           trigger("actAddPatient");
                           processUi(360);
                       }});

    // 9. 新增成功
    g_steps.push_back({QStringLiteral("⑨ 新增成功：表格自动刷新并选中新记录"), [] {
                           afterDialogOpens([](QDialog *dialog) {
                               fillPatientDialog(dialog, QStringLiteral("李文博"),
                                                 QStringLiteral("441900199508123451"),
                                                 QStringLiteral("13800138099"));
                               processUi(180);
                               shoot(QStringLiteral("09_add_dialog.png"));
                               clickDialogButton(dialog, "saveButton");
                           });
                           trigger("actAddPatient");
                           processUi(700);
                           shoot(QStringLiteral("10_add_success.png"));
                           verifySnapshot(QStringLiteral("新增后"));
                           verifyLine(QStringLiteral("新增记录校验：%1")
                                          .arg(scalar(QStringLiteral(
                                              "SELECT name || ' / ' || id_card || ' / ' || sex || ' / ' || mobile FROM patients WHERE id_card = '441900199508123451'"))));
                       }});

    // 10. 修改
    g_steps.push_back({QStringLiteral("⑩ 修改患者：身高、体重、手机号"), [] {
                           g_window->selectPatientRow(QStringLiteral("441900199508123451"));
                           processUi(220);
                           afterDialogOpens([](QDialog *dialog) {
                               shoot(QStringLiteral("11_edit_dialog.png"));
                               if (auto *spin = dialog->findChild<QDoubleSpinBox *>(QStringLiteral("heightSpin")))
                                   spin->setValue(181.5);
                               if (auto *spin = dialog->findChild<QDoubleSpinBox *>(QStringLiteral("weightSpin")))
                                   spin->setValue(72.0);
                               if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("mobileEdit")))
                                   edit->setText(QStringLiteral("13800138098"));
                               clickDialogButton(dialog, "saveButton");
                           });
                           trigger("actEditPatient");
                           processUi(700);
                           shoot(QStringLiteral("12_edit_saved.png"));
                           verifyLine(QStringLiteral("修改后记录：%1")
                                          .arg(scalar(QStringLiteral(
                                              "SELECT height || ' cm / ' || weight || ' kg / ' || mobile FROM patients WHERE id_card = '441900199508123451'"))));
                       }});

    // 11. 自定义代理：性别下拉
    g_steps.push_back({QStringLiteral("⑪ 自定义代理：双击性别单元格弹出下拉框"), [] {
                           QSqlTableModel *model = g_window->patientModel();
                           int row = -1;
                           for (int i = 0; i < model->rowCount(); ++i) {
                               if (model->record(i).value(QStringLiteral("id_card")).toString()
                                   == QStringLiteral("441900199508123451")) {
                                   row = i;
                                   break;
                               }
                           }
                           if (row >= 0) {
                               const int sexColumn = model->fieldIndex(QStringLiteral("sex"));
                               const QString valueBefore = model->index(row, sexColumn).data().toString();
                               g_window->patientView()->setCurrentIndex(model->index(row, sexColumn));
                               g_window->patientView()->edit(model->index(row, sexColumn));
                               processUi(300);
                               auto *combo = g_window->patientView()->findChild<QComboBox *>();
                               if (!combo) {
                                   logLine(QStringLiteral("未找到性别代理编辑器"));
                                   return;
                               }
                               combo->setCurrentIndex(1); // 女
                               combo->showPopup();
                               processUi(500);
                               shoot(QStringLiteral("13_sex_delegate.png"));
                               combo->hidePopup();
                               processUi(200);
                               combo->setFocus();
                               processUi(200);
                               QTest::keyClick(combo, Qt::Key_Return);
                               processUi(300);
                               verifyLine(QStringLiteral("代理下拉编辑前：%1").arg(valueBefore));
                               verifyLine(QStringLiteral("代理修改性别后：%1")
                                              .arg(scalar(QStringLiteral(
                                                  "SELECT sex FROM patients WHERE id_card = '441900199508123451'"))));
                           }
                       }});

    // 12. 删除确认
    g_steps.push_back({QStringLiteral("⑫ 删除确认：弹窗要求二次确认"), [] {
                           g_window->selectPatientRow(QStringLiteral("441900199508123451"));
                           processUi(200);
                           QTimer::singleShot(320, [] {
                               auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                               if (!box) {
                                   logLine(QStringLiteral("未找到删除确认弹窗"));
                                   return;
                               }
                               shoot(QStringLiteral("14_delete_confirm.png"));
                               clickAccept(box);
                           });
                           trigger("actDeletePatient");
                           processUi(700);
                           shoot(QStringLiteral("15_delete_done.png"));
                           verifySnapshot(QStringLiteral("删除后"));
                       }});

    // 13. 医生管理
    g_steps.push_back({QStringLiteral("⑬ 医生管理：关联模型显示科室名称"), [] {
                           gotoPage(1);
                           shoot(QStringLiteral("16_doctors_page.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑭ 新增医生：科室下拉来自 departments 表"), [] {
                           afterDialogOpens([](QDialog *dialog) {
                               if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("empEdit")))
                                   edit->setText(QStringLiteral("D007"));
                               if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("doctorNameEdit")))
                                   edit->setText(QStringLiteral("周敏"));
                               if (auto *combo = dialog->findChild<QComboBox *>(QStringLiteral("deptCombo")))
                                   combo->setCurrentIndex(2);
                               if (auto *combo = dialog->findChild<QComboBox *>(QStringLiteral("titleCombo")))
                                   combo->setCurrentText(QStringLiteral("主治医师"));
                               if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("doctorPhoneEdit")))
                                   edit->setText(QStringLiteral("13800138201"));
                               processUi(200);
                               shoot(QStringLiteral("17_doctor_dialog.png"));
                               clickDialogButton(dialog, "saveButton");
                           });
                           trigger("actAddDoctor");
                           processUi(700);
                           shoot(QStringLiteral("18_doctor_added.png"));
                           verifyLine(QStringLiteral("新增医生：%1")
                                          .arg(scalar(QStringLiteral(
                                              "SELECT d.name || ' / ' || d.title || ' / ' || p.name FROM doctors d JOIN departments p ON p.id = d.dept_id WHERE d.emp_no = 'D007'"))));
                       }});

    // 14. 科室管理
    g_steps.push_back({QStringLiteral("⑮ 科室管理：存在归属医生时禁止删除"), [] {
                           gotoPage(2);
                           shoot(QStringLiteral("19_departments_page.png"));
                           if (auto *view = find<QTableView>("departmentView"))
                               view->selectRow(0);
                           QTimer::singleShot(320, [] {
                               auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                               if (!box) {
                                   logLine(QStringLiteral("未找到科室删除提示"));
                                   return;
                               }
                               shoot(QStringLiteral("20_dept_delete_block.png"));
                               box->button(QMessageBox::Ok)->click();
                           });
                           trigger("actDeleteDepartment");
                           processUi(600);
                       }});

    // 15. 操作日志
    g_steps.push_back({QStringLiteral("⑯ 操作日志：登录与增删改查全部落库"), [] {
                           gotoPage(3);
                           processUi(320);
                           shoot(QStringLiteral("21_logs_page.png"));
                           verifyLine(QStringLiteral("日志条数：%1")
                                          .arg(scalar(QStringLiteral("SELECT COUNT(*) FROM logs"))));
                       }});

    // 16. 通用查询
    g_steps.push_back({QStringLiteral("⑰ 数据查询：QSqlQuery 执行只读 SQL"), [] {
                           gotoPage(4);
                           if (auto *edit = find<QPlainTextEdit>("sqlEdit"))
                               edit->setPlainText(QStringLiteral(
                                   "SELECT name, sex, age, mobile\nFROM patients\nWHERE age >= 60\nORDER BY age DESC;"));
                           click("execQueryButton");
                           processUi(400);
                           shoot(QStringLiteral("22_sql_result.png"));
                       }});

    g_steps.push_back({QStringLiteral("⑱ 数据查询：拒绝非 SELECT 语句，保护数据"), [] {
                           if (auto *edit = find<QPlainTextEdit>("sqlEdit"))
                               edit->setPlainText(QStringLiteral("DELETE FROM patients WHERE id = 1;"));
                           click("execQueryButton");
                           processUi(360);
                           shoot(QStringLiteral("23_sql_rejected.png"));
                       }});

    // 17. 关于页
    g_steps.push_back({QStringLiteral("⑲ 关于本系统：开发者学号、姓名与数据库概况"), [] {
                           gotoPage(5);
                           processUi(260);
                           shoot(QStringLiteral("24_about_page.png"));
                       }});

    // 18. 退出登录
    g_steps.push_back({QStringLiteral("⑳ 退出登录：返回登录页，会话结束"), [] {
                           click("logoutButton");
                           processUi(420);
                           shoot(QStringLiteral("25_login_after_logout.png"));
                           verifySnapshot(QStringLiteral("退出前"));
                       }});
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyleSheet(QString::fromUtf8(kAppStyleSheet));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));

    const QStringList args = app.arguments();
    if (args.size() < 3) {
        qWarning("用法: HospitalSystemShots <截图目录> <演示数据目录> [--record <帧目录>] [--dbfail]");
        return 2;
    }
    g_shotDir = args.at(1);
    g_dataDir = args.at(2);
    bool dbFail = false;
    for (int i = 3; i < args.size(); ++i) {
        if (args.at(i) == QStringLiteral("--record") && i + 1 < args.size())
            g_frameDir = args.at(++i);
        else if (args.at(i) == QStringLiteral("--dbfail"))
            dbFail = true;
    }

    QDir().mkpath(g_shotDir);
    QDir().mkpath(g_dataDir);
    if (!g_frameDir.isEmpty()) {
        QDir().mkpath(g_frameDir);
        QDir dir(g_frameDir);
        for (const QString &name : dir.entryList({QStringLiteral("frame_*.png")}, QDir::Files))
            dir.remove(name);
    }

    g_logPath = QDir(g_shotDir).filePath(QStringLiteral("_shots.log"));
    g_verifyPath = QDir(g_dataDir).filePath(QStringLiteral("验证日志.txt"));
    QFile::remove(g_logPath);
    QFile::remove(g_verifyPath);
    logLine(QStringLiteral("=== 演示开始 %1 ===")
                .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
    verifyLine(QStringLiteral("实验三 数据一致性验证日志"));
    verifyLine(QStringLiteral("生成时间：%1")
                   .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));

    if (dbFail) {
        qputenv("HOSPITAL_DB_DIR", QByteArrayLiteral("Z:\\hospital_not_exist\\data"));
    }

    MainWindow window;
    g_window = &window;
    // 录屏/截图期间保持窗口在最前，避免其他编辑器窗口抢焦点导致截到别人的界面
    window.setWindowFlag(Qt::WindowStaysOnTopHint, true);
    window.resize(1280, 800);
    window.move(0, 0);
    window.show();
    processUi(600);

    if (g_frameDir.isEmpty() == false) {
        g_frameTimer = new QTimer(&app);
        g_frameTimer->setInterval(100);
        QObject::connect(g_frameTimer, &QTimer::timeout, captureFrame);
        g_frameTimer->start();
    }

    if (dbFail) {
        g_caption = QStringLiteral("数据库连接失败：明确提示错误原因与可用的 SQL 驱动");
        QTimer::singleShot(900, [] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box) {
                shoot(QStringLiteral("26_db_error.png"));
                box->button(QMessageBox::Ok)->click();
            } else {
                shoot(QStringLiteral("26_db_error.png"));
            }
            processUi(500);
            shoot(QStringLiteral("27_db_error_login.png"));
            logLine(QStringLiteral("数据库失败演示完成"));
            if (g_frameTimer)
                g_frameTimer->stop();
            captureFrame();
            QCoreApplication::quit();
        });
        return app.exec();
    }

    buildSteps();
    QTimer::singleShot(400, runNextStep);
    return app.exec();
}
