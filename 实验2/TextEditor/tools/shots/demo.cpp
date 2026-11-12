// 演示 / 截图 / 录屏驱动程序（不参与正式程序，仅供生成实验报告素材）
// 用法：TextEditorShots.exe <截图输出目录> <演示数据目录> [--record <帧目录>]
//
// 说明：
//   * 通过 MainWindow 的公开接口与 QAction 触发真实操作，与手工操作走同一套代码路径；
//   * 截图用 QScreen::grabWindow 抓取窗口（含标题栏）与对话框区域；
//   * 模态对话框用 QTimer::singleShot 在嵌套事件循环里抓图，再点击指定按钮关闭。

#include "aboutdialog.h"
#include "codeeditor.h"
#include "finddialog.h"
#include "mainwindow.h"
#include "replacedialog.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFont>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QTextCursor>
#include <QTimer>
#include <QtWidgets>

#include <functional>
#include <vector>

// ---------------------------------------------------------------------------
namespace {

QString g_shotDir;          // 截图输出目录
QString g_dataDir;          // 演示数据目录
QString g_frameDir;         // 录屏帧目录（为空表示不录屏）
QString g_logPath;

MainWindow *g_window = nullptr;
QString g_caption;          // 当前步骤说明（录屏时画在画面上）
int g_frameIndex = 0;
QElapsedTimer g_recordClock;
QTimer *g_recordTimer = nullptr;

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

/// 主窗口 + 所有可见顶层窗口（对话框、菜单）的包围矩形，四周留出标题栏与阴影
QRect appFrameRect()
{
    QRect rect = g_window->frameGeometry();
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget *w : widgets) {
        if (w == g_window || !w->isVisible())
            continue;
        if (w->windowType() == Qt::ToolTip)
            continue;
        if (w->parentWidget())
            rect = rect.united(w->frameGeometry());
    }
    return rect.adjusted(-10, -10, 10, 10);
}

QPixmap grabRect(const QRect &rect)
{
    return g_window->screen()->grabWindow(0, rect.x(), rect.y(), rect.width(), rect.height());
}

void processUi(int ms = 120)
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, ms);
    QThread::msleep(static_cast<unsigned long>(ms));
    QCoreApplication::processEvents(QEventLoop::AllEvents, ms);
}

void shoot(const QString &name)
{
    processUi(260);
    const QPixmap pixmap = grabRect(appFrameRect());
    const QString path = QDir(g_shotDir).filePath(name);
    if (pixmap.isNull() || !pixmap.save(path)) {
        logLine(QStringLiteral("截图失败: %1").arg(path));
        return;
    }
    logLine(QStringLiteral("截图: %1 (%2x%3)").arg(name).arg(pixmap.width()).arg(pixmap.height()));
}

void popupMenu(QMenu *menu)
{
    QMenuBar *bar = g_window->menuBar();
    for (QAction *action : bar->actions()) {
        if (action->menu() == menu) {
            const QRect geometry = bar->actionGeometry(action);
            const QPoint pos = bar->mapToGlobal(QPoint(geometry.left(), bar->height()));
            menu->popup(pos);
            processUi(180);
            return;
        }
    }
    menu->popup(g_window->mapToGlobal(QPoint(20, 40)));
    processUi(180);
}

/// 模态对话框出现后抓图，然后点击文字为 buttonText 的按钮（为空则关闭/取消）
void scheduleModalShot(const QString &name, const QString &buttonText = QString(),
                       int delayMs = 550)
{
    QTimer::singleShot(delayMs, [name, buttonText]() {
        QWidget *modal = QApplication::activeModalWidget();
        if (!modal) {
            logLine(QStringLiteral("没有找到模态对话框: %1").arg(name));
            return;
        }
        processUi(150);
        const QRect rect =
            g_window->frameGeometry().united(modal->frameGeometry()).adjusted(-10, -10, 10, 10);
        const QPixmap pixmap = grabRect(rect);
        const QString path = QDir(g_shotDir).filePath(name);
        if (!pixmap.isNull())
            pixmap.save(path);
        logLine(QStringLiteral("截图(模态): %1 (%2x%3)").arg(name).arg(pixmap.width()).arg(pixmap.height()));

        if (auto *box = qobject_cast<QMessageBox *>(modal)) {
            for (QAbstractButton *button : box->buttons()) {
                if (button->text().remove(QLatin1Char('&')) == buttonText) {
                    button->click();
                    return;
                }
            }
            box->reject();
            return;
        }
        modal->close();
    });
}

QString sampleText()
{
    return QStringLiteral(
        "Qt 应用程序开发 · 实验二  简单文本编辑器\n"
        "============================================================\n"
        "\n"
        "一、实验目的\n"
        "    1. 掌握混合式 UI 设计的方法：主窗口在 Qt Designer 中完成，\n"
        "       对话框用代码 + 布局管理器实现。\n"
        "    2. 掌握工具栏与菜单栏的 Action 组织方式，按功能分组。\n"
        "    3. 掌握 QPlainTextEdit 的编辑操作与文本文件读写。\n"
        "\n"
        "二、文本样本\n"
        "    QPlainTextEdit 是 Qt 提供的纯文本编辑控件，支持撤销/重做、\n"
        "    剪切/复制/粘贴、查找替换与自动换行；CodeEditor 在其基础上\n"
        "    增加了行号栏。\n"
        "\n"
        "    // 保存文件的核心代码片段\n"
        "    QTextStream out(&file);\n"
        "    out.setEncoding(QStringConverter::Utf8);\n"
        "    out << editor->toPlainText();\n"
        "\n"
        "三、长行换行测试\n"
        "    这一行故意写得很长，用来验证“自动换行”功能：当窗口宽度不足时，文本应当在视口右边界自动折行，"
        "并且不出现水平滚动条；关闭自动换行后，本行恢复为单行显示并出现水平滚动条。\n"
        "\n"
        "四、实验待办\n"
        "    [x] 文件的新建 / 打开 / 保存 / 另存为\n"
        "    [x] 撤销 / 重做 / 剪切 / 复制 / 粘贴 / 全选\n"
        "    [x] 行号显示（从 QPlainTextEdit 派生 + promote）\n"
        "    [x] 定时自动保存（每 30 秒）\n"
        "    [x] 查找与替换（未找到、循环查找、全部替换）\n");
}

void writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write(data);
}

void runNext()
{
    if (g_stepIndex >= g_steps.size()) {
        logLine(QStringLiteral("全部步骤完成"));
        QApplication::quit();
        return;
    }
    const Step step = g_steps[g_stepIndex++];
    logLine(QStringLiteral("[%1/%2] %3").arg(g_stepIndex).arg(g_steps.size()).arg(step.caption));
    g_caption = step.caption;
    step.run();
    QTimer::singleShot(1100, [] { runNext(); });
}

void recordFrame()
{
    if (g_frameDir.isEmpty())
        return;
    QPixmap pixmap = grabRect(appFrameRect());
    if (pixmap.isNull())
        return;

    QImage image = pixmap.toImage();
    image.setDevicePixelRatio(1.0);          // 统一按设备像素绘制，避免 DPR 二次缩放
    const qreal dpr = pixmap.devicePixelRatio();
    const int barHeight = static_cast<int>(38 * dpr);

    // 说明条画在画面下方，不遮挡窗口标题栏与状态栏
    QImage canvas(image.width(), image.height() + barHeight, QImage::Format_RGB32);
    QPainter painter(&canvas);
    painter.fillRect(canvas.rect(), QColor(23, 42, 74));
    painter.drawImage(0, 0, image);

    QFont font = painter.font();
    font.setPointSizeF(11 * dpr);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(QColor(0xff, 0xdd, 0x87));
    painter.drawText(QRect(static_cast<int>(14 * dpr), image.height(),
                           image.width(), barHeight),
                     Qt::AlignVCenter | Qt::AlignLeft, g_caption);
    painter.end();

    canvas.save(QDir(g_frameDir).filePath(
                    QStringLiteral("f_%1.jpg").arg(g_frameIndex, 4, 10, QChar('0'))),
                "JPG", 85);
    ++g_frameIndex;
}

} // namespace

// ---------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("TextEditorShots"));

    const QStringList args = QApplication::arguments();
    if (args.size() < 3) {
        qWarning("用法: TextEditorShots <截图目录> <数据目录> [--record <帧目录>]");
        return 2;
    }
    g_shotDir = args.at(1);
    g_dataDir = args.at(2);
    for (int i = 3; i + 1 < args.size(); ++i) {
        if (args.at(i) == QStringLiteral("--record"))
            g_frameDir = args.at(i + 1);
    }
    QDir().mkpath(g_shotDir);
    QDir().mkpath(g_dataDir);
    if (!g_frameDir.isEmpty())
        QDir().mkpath(g_frameDir);
    g_logPath = QDir(g_shotDir).filePath(QStringLiteral("_shots.log"));
    QFile::remove(g_logPath);

    MainWindow window;
    g_window = &window;

    // 让窗口适应屏幕，保证截图里能看到完整窗口与状态栏
    const QRect available = window.screen()->availableGeometry();
    logLine(QStringLiteral("屏幕可用区域: %1x%2, DPR %3")
                .arg(available.width())
                .arg(available.height())
                .arg(window.screen()->devicePixelRatio()));
    window.resize(qMin(1180, available.width() - 40), qMin(700, available.height() - 60));
    window.move(available.left() + 16, available.top() + 16);
    window.show();
    processUi(500);

    // 演示数据
    const QString samplePath = QDir(g_dataDir).filePath(QStringLiteral("样例文本.txt"));
    const QString binaryPath = QDir(g_dataDir).filePath(QStringLiteral("图片数据.bin"));
    writeFile(samplePath, sampleText().toUtf8());
    QByteArray binary("BIN\0\0\0\1\2\3\xff\xfe\x00\x01binary-data", 26);
    writeFile(binaryPath, binary);

    CodeEditor *editor = window.editor();
    FindDialog *find = window.findDialog();
    ReplaceDialog *replace = window.replaceDialog();

    const QRect frame = window.frameGeometry();
    const auto placeDialog = [frame](QWidget *dialog) {
        dialog->adjustSize();
        dialog->move(frame.right() - dialog->width() - 40, frame.top() + 200);
    };

    // ------------------------------------------------------------------
    // 步骤脚本
    // ------------------------------------------------------------------
    g_steps = {
        {QStringLiteral("打开样例文本文件"), [&] {
             window.openFile(samplePath);
             editor->moveCursor(QTextCursor::Start);
             shoot(QStringLiteral("01_main_window.png"));
         }},

        {QStringLiteral("文件菜单：新建 / 打开 / 保存 / 另存为 / 退出"), [&] {
             popupMenu(window.findChild<QMenu *>(QStringLiteral("menuFile")));
             shoot(QStringLiteral("02_menu_file.png"));
             window.findChild<QMenu *>(QStringLiteral("menuFile"))->hide();
         }},

        {QStringLiteral("编辑菜单：未选中文本时剪切/复制为灰色"), [&] {
             editor->moveCursor(QTextCursor::Start);
             popupMenu(window.findChild<QMenu *>(QStringLiteral("menuEdit")));
             shoot(QStringLiteral("03_menu_edit_disabled.png"));
             window.findChild<QMenu *>(QStringLiteral("menuEdit"))->hide();
         }},

        {QStringLiteral("格式与视图菜单"), [&] {
             popupMenu(window.findChild<QMenu *>(QStringLiteral("menuFormat")));
             shoot(QStringLiteral("04_menu_format.png"));
             window.findChild<QMenu *>(QStringLiteral("menuFormat"))->hide();
         }},

        {QStringLiteral("关于对话框"), [&] {
             scheduleModalShot(QStringLiteral("05_about_dialog.png"), QString(), 700);
             window.showAboutDialog();
         }},

        {QStringLiteral("查找对话框：定位到匹配项"), [&] {
             find->setSearchText(QStringLiteral("QPlainTextEdit"));
             window.findChild<QAction *>(QStringLiteral("actionFind"))->trigger();
             placeDialog(find);
             QMetaObject::invokeMethod(&window, "findNext");
             shoot(QStringLiteral("06_find_dialog.png"));
         }},

        {QStringLiteral("查找不存在的字符串"), [&] {
             find->setSearchText(QStringLiteral("QWidgetStack"));
             QMetaObject::invokeMethod(&window, "findNext");
             shoot(QStringLiteral("07_find_not_found.png"));
         }},

        {QStringLiteral("替换单个匹配项"), [&] {
             find->hide();
             replace->setSearchText(QStringLiteral("CodeEditor"));
             replace->setReplacementText(QStringLiteral("Editor"));
             replace->show();
             replace->raise();
             placeDialog(replace);
             processUi(200);
             QMetaObject::invokeMethod(&window, "replaceFindNext");   // 先定位
             QMetaObject::invokeMethod(&window, "replaceOne");        // 替换后继续定位下一处
             shoot(QStringLiteral("08_replace_one.png"));
         }},

        {QStringLiteral("替换对话框：全部替换"), [&] {
             replace->setSearchText(QStringLiteral("QPlainTextEdit"));
             replace->setReplacementText(QStringLiteral("QTextEdit"));
             processUi(200);
             QMetaObject::invokeMethod(&window, "replaceAll");
             shoot(QStringLiteral("09_replace_all.png"));
         }},

        {QStringLiteral("撤销与重做"), [&] {
             replace->hide();
             window.findChild<QAction *>(QStringLiteral("actionUndo"))->trigger();
             window.findChild<QAction *>(QStringLiteral("actionUndo"))->trigger();
             popupMenu(window.findChild<QMenu *>(QStringLiteral("menuEdit")));
             shoot(QStringLiteral("10_undo_redo.png"));
             window.findChild<QMenu *>(QStringLiteral("menuEdit"))->hide();
         }},

        {QStringLiteral("字体、字体颜色与背景色"), [&] {
             QFont font(QStringLiteral("Consolas"));
             font.setStyleHint(QFont::Monospace);
             font.setPointSize(13);
             window.applyEditorFont(font);
             window.applyTextColor(QColor(0x1b, 0x27, 0x33));
             window.applyBackgroundColor(QColor(0xff, 0xf7, 0xe2));
             shoot(QStringLiteral("11_font_and_color.png"));
         }},

        {QStringLiteral("自动换行"), [&] {
             window.findChild<QAction *>(QStringLiteral("actionWordWrap"))->setChecked(true);
             editor->moveCursor(QTextCursor::End);
             shoot(QStringLiteral("12_word_wrap.png"));
         }},

        {QStringLiteral("行号显示与隐藏"), [&] {
             window.findChild<QAction *>(QStringLiteral("actionWordWrap"))->setChecked(false);
             window.findChild<QAction *>(QStringLiteral("actionLineNumbers"))->setChecked(true);
             shoot(QStringLiteral("13b_line_numbers_on.png"));
             window.findChild<QAction *>(QStringLiteral("actionLineNumbers"))->setChecked(false);
             shoot(QStringLiteral("13_line_numbers_off.png"));
             window.findChild<QAction *>(QStringLiteral("actionLineNumbers"))->setChecked(true);
         }},

        {QStringLiteral("隐藏工具栏"), [&] {
             window.findChild<QAction *>(QStringLiteral("actionToolBar"))->setChecked(false);
             shoot(QStringLiteral("14_toolbar_hidden.png"));
             window.findChild<QAction *>(QStringLiteral("actionToolBar"))->setChecked(true);
         }},

        {QStringLiteral("未保存就关闭窗口的提示"), [&] {
             editor->moveCursor(QTextCursor::End);
             editor->insertPlainText(QStringLiteral("\n（演示：这行新增内容尚未保存）"));
             processUi(150);
             scheduleModalShot(QStringLiteral("15_unsaved_close_prompt.png"),
                               QStringLiteral("取消"), 700);
             window.close();
         }},

        {QStringLiteral("打开不存在的文件"), [&] {
             scheduleModalShot(QStringLiteral("16_open_missing_file.png"),
                               QStringLiteral("确定"), 650);
             window.openFile(QDir(g_dataDir).filePath(QStringLiteral("不存在.txt")));
         }},

        {QStringLiteral("打开二进制文件的提示"), [&] {
             scheduleModalShot(QStringLiteral("17_open_binary_file.png"),
                               QStringLiteral("取消"), 650);
             window.openFile(binaryPath);
         }},

        {QStringLiteral("保存到无效路径失败"), [&] {
             scheduleModalShot(QStringLiteral("18_save_error.png"), QStringLiteral("确定"), 650);
             window.saveFileTo(QDir(g_dataDir).filePath(QStringLiteral("不存在的目录/输出.txt")));
         }},

        {QStringLiteral("开启定时自动保存"), [&] {
             window.saveFileTo(samplePath);
             window.findChild<QAction *>(QStringLiteral("actionAutoSave"))->setChecked(true);
             processUi(200);
             shoot(QStringLiteral("19_auto_save.png"));
         }},

        {QStringLiteral("另存为新文件后标题自动更新"), [&] {
             const QString newPath = QDir(g_dataDir).filePath(QStringLiteral("实验二-输出.txt"));
             window.saveFileTo(newPath);
             editor->moveCursor(QTextCursor::Start);
             processUi(250);
             shoot(QStringLiteral("20_save_as_title.png"));
         }},

        {QStringLiteral("新建空白文档"), [&] {
             window.findChild<QAction *>(QStringLiteral("actionNew"))->trigger();
             processUi(200);
             shoot(QStringLiteral("21_new_file.png"));
         }},
    };

    if (!g_frameDir.isEmpty()) {
        g_recordClock.start();
        g_recordTimer = new QTimer(&app);
        g_recordTimer->setInterval(220);
        QObject::connect(g_recordTimer, &QTimer::timeout, [] { recordFrame(); });
        g_recordTimer->start();
    }

    QTimer::singleShot(900, [] { runNext(); });
    const int exitCode = app.exec();

    if (g_recordTimer)
        g_recordTimer->stop();
    logLine(QStringLiteral("录制帧数: %1, 用时 %2 ms").arg(g_frameIndex)
                .arg(g_recordClock.isValid() ? g_recordClock.elapsed() : 0));
    return exitCode;
}
