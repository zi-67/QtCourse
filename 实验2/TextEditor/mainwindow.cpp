#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "aboutdialog.h"
#include "codeeditor.h"
#include "finddialog.h"
#include "replacedialog.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QFontMetricsF>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStringConverter>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QTime>
#include <QTimer>
#include <QToolBar>

namespace {

constexpr int kAutoSaveIntervalMs = 30 * 1000;   // 定时自动保存间隔：30 秒

/// 按“UTF-8 → 系统本地编码”的顺序解码文件内容，尽量避免乱码
QString decodeFileContent(const QByteArray &raw)
{
    if (raw.startsWith("\xEF\xBB\xBF")) {                            // UTF-8 BOM
        return QString::fromUtf8(raw.mid(3));
    }
    if (raw.startsWith("\xFF\xFE") || raw.startsWith("\xFE\xFF")) {  // UTF-16 BOM
        QStringDecoder utf16(QStringConverter::Utf16);
        return utf16.decode(raw);
    }

    QStringDecoder utf8(QStringConverter::Utf8);
    const QString text = utf8.decode(raw);
    if (!utf8.hasError())
        return text;

    // 不是合法的 UTF-8：再按系统本地编码（中文 Windows 下通常是 GBK）尝试一次
    QStringDecoder local(QStringConverter::System);
    const QString localText = local.decode(raw);
    if (!local.hasError())
        return localText;

    return text;    // 仍失败时保留 UTF-8 结果（非法字节显示为替换字符）
}

/// 是否为“词字符”，用于全字匹配判断
bool isWordCharacter(const QChar &c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_');
}

/**
 * 显示一个按钮文字可控的消息框。
 *
 * QMessageBox 的标准按钮（Save/Discard/Cancel…）文字来自 Qt 自带翻译文件，
 * 未安装 qtbase_zh_CN.qm 时会显示英文。这里统一用 addButton() 指定中文按钮，
 * 保证界面上所有提示文字与程序其余部分风格一致。
 *
 * @return 被点击按钮在 buttonLabels 中的下标；按 Esc 或关闭窗口时返回 -1
 */
int showMessageBox(QWidget *parent, QMessageBox::Icon icon, const QString &title,
                   const QString &text, const QStringList &buttonLabels, int defaultIndex = 0)
{
    QMessageBox box(icon, title, text, QMessageBox::NoButton, parent);
    QList<QPushButton *> buttons;
    for (const QString &label : buttonLabels)
        buttons.append(box.addButton(label, QMessageBox::ActionRole));
    if (buttons.isEmpty())
        return -1;
    box.setDefaultButton(buttons.at(qBound(0, defaultIndex, buttons.size() - 1)));
    box.exec();

    const int index = buttons.indexOf(qobject_cast<QPushButton *>(box.clickedButton()));
    return index;
}

} // namespace

// ---------------------------------------------------------------------------
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    m_editor = ui->editor;

    m_lastDirectory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (m_lastDirectory.isEmpty())
        m_lastDirectory = QDir::homePath();

    // ---------------- 编辑器初始状态 ----------------
    QFont editorFont(QStringLiteral("Consolas"));
    editorFont.setStyleHint(QFont::Monospace);
    editorFont.setPointSize(11);
    applyEditorFont(editorFont);
    m_editor->setPlaceholderText(
        tr("在此输入文本，或使用“文件 → 打开”载入已有的文本文件……"));
    m_editor->setLineNumbersVisible(ui->actionLineNumbers->isChecked());
    m_editor->document()->setModified(false);

    // ---------------- 状态栏 ----------------
    const auto makeStatusLabel = [this](int minWidth) {
        auto *label = new QLabel(this);
        label->setMinimumWidth(minWidth);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet(QStringLiteral("padding: 0 8px; color: #333333;"));
        return label;
    };
    m_labelPosition = makeStatusLabel(110);
    m_labelChars = makeStatusLabel(90);
    m_labelModified = makeStatusLabel(80);
    m_labelAutoSave = makeStatusLabel(120);

    statusBar()->addPermanentWidget(m_labelPosition);
    statusBar()->addPermanentWidget(m_labelChars);
    statusBar()->addPermanentWidget(m_labelModified);
    statusBar()->addPermanentWidget(m_labelAutoSave);

    // ---------------- 文件菜单 ----------------
    connect(ui->actionNew, &QAction::triggered, this, &MainWindow::newFile);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::openFileDialog);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::saveFile);
    connect(ui->actionSaveAs, &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::close);

    // ---------------- 编辑菜单 ----------------
    connect(ui->actionUndo, &QAction::triggered, m_editor, &QPlainTextEdit::undo);
    connect(ui->actionRedo, &QAction::triggered, m_editor, &QPlainTextEdit::redo);
    connect(ui->actionCut, &QAction::triggered, m_editor, &QPlainTextEdit::cut);
    connect(ui->actionCopy, &QAction::triggered, m_editor, &QPlainTextEdit::copy);
    connect(ui->actionPaste, &QAction::triggered, m_editor, &QPlainTextEdit::paste);
    connect(ui->actionSelectAll, &QAction::triggered, m_editor, &QPlainTextEdit::selectAll);

    // ---------------- 格式菜单 ----------------
    connect(ui->actionFont, &QAction::triggered, this, &MainWindow::chooseFont);
    connect(ui->actionFontColor, &QAction::triggered, this, &MainWindow::chooseFontColor);
    connect(ui->actionBackgroundColor, &QAction::triggered,
            this, &MainWindow::chooseBackgroundColor);
    connect(ui->actionWordWrap, &QAction::toggled, this, &MainWindow::toggleWordWrap);
    connect(ui->actionLineNumbers, &QAction::toggled, this, &MainWindow::toggleLineNumbers);

    // ---------------- 视图菜单 ----------------
    connect(ui->actionToolBar, &QAction::toggled, this, &MainWindow::toggleToolBars);
    connect(ui->actionStatusBar, &QAction::toggled, statusBar(), &QWidget::setVisible);
    connect(ui->actionAutoSave, &QAction::toggled, this, &MainWindow::toggleAutoSave);

    // ---------------- 查找、替换与帮助 ----------------
    connect(ui->actionFind, &QAction::triggered, this, &MainWindow::showFindDialog);
    connect(ui->actionReplace, &QAction::triggered, this, &MainWindow::showReplaceDialog);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::showAboutDialog);
    connect(ui->actionAboutQt, &QAction::triggered, qApp, &QApplication::aboutQt);

    // ---------------- 编辑动作的使能状态 ----------------
    connect(m_editor, &QPlainTextEdit::copyAvailable, this, &MainWindow::updateEditActions);
    connect(m_editor, &QPlainTextEdit::undoAvailable, ui->actionUndo, &QAction::setEnabled);
    connect(m_editor, &QPlainTextEdit::redoAvailable, ui->actionRedo, &QAction::setEnabled);
    connect(m_editor, &QPlainTextEdit::textChanged, this, &MainWindow::updateEditActions);
    connect(QApplication::clipboard(), &QClipboard::dataChanged,
            this, &MainWindow::updateEditActions);

    // ---------------- 状态栏与标题栏刷新 ----------------
    connect(m_editor, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(m_editor, &QPlainTextEdit::textChanged, this, &MainWindow::updateStatusBar);
    connect(m_editor->document(), &QTextDocument::modificationChanged,
            this, &MainWindow::updateWindowTitle);
    connect(m_editor->document(), &QTextDocument::modificationChanged,
            this, &MainWindow::updateStatusBar);

    // ---------------- 定时自动保存 ----------------
    m_autoSaveTimer = new QTimer(this);
    m_autoSaveTimer->setInterval(kAutoSaveIntervalMs);
    connect(m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::autoSave);

    ui->actionUndo->setEnabled(false);
    ui->actionRedo->setEnabled(false);

    updateWindowTitle();
    updateStatusBar();
    updateEditActions();
    updateAutoSaveState();
    m_editor->setFocus();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------------------------------------------------------------------
// 文件操作
// ---------------------------------------------------------------------------
QString MainWindow::displayFileName() const
{
    if (m_filePath.isEmpty())
        return tr("未命名");
    return QFileInfo(m_filePath).fileName();
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;

    m_editor->clear();
    m_filePath.clear();
    m_editor->document()->setModified(false);

    updateWindowTitle();
    updateStatusBar();
    statusBar()->showMessage(tr("已新建空白文档"), 4000);
}

void MainWindow::openFileDialog()
{
    if (!maybeSave())
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, tr("打开文件"), m_lastDirectory,
        tr("文本文件 (*.txt *.md *.log *.ini *.cpp *.h);;所有文件 (*)"));
    if (path.isEmpty()) {
        statusBar()->showMessage(tr("已取消打开"), 3000);
        return;
    }

    m_lastDirectory = QFileInfo(path).absolutePath();
    openFile(path);
}

bool MainWindow::openFile(const QString &path)
{
    const QFileInfo info(path);

    // 边界情况 1：文件不存在
    if (!info.exists()) {
        showMessageBox(this, QMessageBox::Critical, tr("打开失败"),
                       tr("文件不存在：\n%1\n\n请检查文件名或路径是否正确。")
                           .arg(QDir::toNativeSeparators(path)),
                       {tr("确定")});
        statusBar()->showMessage(tr("打开失败：文件不存在"), 5000);
        return false;
    }

    // 边界情况 2：路径指向文件夹
    if (info.isDir()) {
        showMessageBox(this, QMessageBox::Warning, tr("打开失败"),
                       tr("“%1”是一个文件夹，不能作为文本文件打开。")
                           .arg(QDir::toNativeSeparators(path)),
                       {tr("确定")});
        statusBar()->showMessage(tr("打开失败：目标是文件夹"), 5000);
        return false;
    }

    // 边界情况 3：没有读取权限
    if (!info.isReadable()) {
        showMessageBox(this, QMessageBox::Warning, tr("打开失败"),
                       tr("没有读取“%1”的权限。").arg(info.fileName()), {tr("确定")});
        statusBar()->showMessage(tr("打开失败：没有读取权限"), 5000);
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        showMessageBox(this, QMessageBox::Critical, tr("打开失败"),
                       tr("无法打开文件：\n%1\n\n原因：%2")
                           .arg(QDir::toNativeSeparators(path), file.errorString()),
                       {tr("确定")});
        statusBar()->showMessage(tr("打开失败：%1").arg(file.errorString()), 5000);
        return false;
    }

    const QByteArray raw = file.readAll();
    const bool readError = (file.error() != QFileDevice::NoError);
    const QString errorString = file.errorString();
    file.close();

    if (readError) {
        showMessageBox(this, QMessageBox::Critical, tr("打开失败"),
                       tr("读取文件时发生错误：%1").arg(errorString), {tr("确定")});
        return false;
    }

    // 边界情况 4：文件含 NUL 字节，多半不是纯文本，先向用户确认
    if (raw.contains('\0')) {
        const int answer = showMessageBox(
            this, QMessageBox::Warning, tr("文件格式提示"),
            tr("“%1”中包含二进制数据，可能不是纯文本文件。\n如果继续按文本方式打开，"
               "其中的非文本内容可能显示为乱码。\n\n仍要打开吗？")
                .arg(info.fileName()),
            {tr("继续打开"), tr("取消")}, 1);
        if (answer != 0) {
            statusBar()->showMessage(tr("已取消打开“%1”").arg(info.fileName()), 4000);
            return false;
        }
    }

    m_editor->setPlainText(decodeFileContent(raw));
    m_filePath = path;
    m_editor->document()->setModified(false);
    m_editor->moveCursor(QTextCursor::Start);

    updateWindowTitle();
    updateStatusBar();
    statusBar()->showMessage(
        tr("已打开 %1（%2 KB）")
            .arg(QDir::toNativeSeparators(path))
            .arg(QString::number(raw.size() / 1024.0, 'f', 1)),
        6000);
    return true;
}

bool MainWindow::saveFile()
{
    if (m_filePath.isEmpty())
        return saveFileAs();
    return saveFileTo(m_filePath);
}

bool MainWindow::saveFileAs()
{
    const QString suggestedName = m_filePath.isEmpty()
                                      ? QDir(m_lastDirectory).filePath(tr("未命名.txt"))
                                      : m_filePath;
    const QString path = QFileDialog::getSaveFileName(
        this, tr("另存为"), suggestedName, tr("文本文件 (*.txt);;所有文件 (*)"));
    if (path.isEmpty()) {
        statusBar()->showMessage(tr("已取消保存"), 3000);
        return false;
    }

    m_lastDirectory = QFileInfo(path).absolutePath();
    return saveFileTo(path);
}

bool MainWindow::saveFileTo(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        showMessageBox(this, QMessageBox::Critical, tr("保存失败"),
                       tr("无法写入文件：\n%1\n\n原因：%2\n\n"
                          "请确认目标目录存在并且有写入权限。")
                           .arg(QDir::toNativeSeparators(path), file.errorString()),
                       {tr("确定")});
        statusBar()->showMessage(tr("保存失败：%1").arg(file.errorString()), 5000);
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);     // 统一用 UTF-8 保存，避免跨平台乱码
#else
    out.setCodec("UTF-8");
#endif
    out << m_editor->toPlainText();
    out.flush();

    const bool writeError = (out.status() != QTextStream::Ok)
                            || (file.error() != QFileDevice::NoError);
    const QString errorString = file.errorString();
    file.close();

    if (writeError) {
        showMessageBox(this, QMessageBox::Critical, tr("保存失败"),
                       tr("写入文件时发生错误：%1").arg(errorString), {tr("确定")});
        statusBar()->showMessage(tr("保存失败：%1").arg(errorString), 5000);
        return false;
    }

    m_filePath = path;
    m_editor->document()->setModified(false);

    updateWindowTitle();
    updateStatusBar();
    statusBar()->showMessage(tr("已保存到 %1").arg(QDir::toNativeSeparators(path)), 6000);
    return true;
}

bool MainWindow::maybeSave()
{
    if (!m_editor->document()->isModified())
        return true;

    const int answer = showMessageBox(
        this, QMessageBox::Warning, tr("未保存的修改"),
        tr("文档“%1”已被修改，是否保存修改？").arg(displayFileName()),
        {tr("保存"), tr("不保存"), tr("取消")}, 0);

    if (answer == 0)
        return saveFile();
    if (answer == 2 || answer < 0)
        return false;
    return true;    // 选择“不保存”
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

// ---------------------------------------------------------------------------
// 编辑动作状态
// ---------------------------------------------------------------------------
void MainWindow::updateEditActions()
{
    const bool hasSelection = m_editor->textCursor().hasSelection();
    ui->actionCut->setEnabled(hasSelection);
    ui->actionCopy->setEnabled(hasSelection);
    ui->actionPaste->setEnabled(m_editor->canPaste());
    ui->actionSelectAll->setEnabled(!m_editor->document()->isEmpty());
}

// ---------------------------------------------------------------------------
// 格式设置
// ---------------------------------------------------------------------------
void MainWindow::applyEditorFont(const QFont &font)
{
    m_editor->setFont(font);
    m_editor->setTabStopDistance(QFontMetricsF(font).horizontalAdvance(QLatin1Char(' ')) * 4);
}

void MainWindow::chooseFont()
{
    bool ok = false;
    const QFont font = QFontDialog::getFont(&ok, m_editor->font(), this, tr("设置字体"));
    if (!ok) {
        statusBar()->showMessage(tr("已取消字体设置"), 3000);
        return;
    }

    applyEditorFont(font);
    statusBar()->showMessage(
        tr("字体已设置为 %1 %2 磅").arg(font.family()).arg(font.pointSize()), 4000);
}

void MainWindow::applyTextColor(const QColor &color)
{
    if (!color.isValid())
        return;

    QPalette palette = m_editor->palette();
    palette.setColor(QPalette::Text, color);
    palette.setColor(QPalette::WindowText, color);
    m_editor->setPalette(palette);
}

void MainWindow::chooseFontColor()
{
    const QColor color = QColorDialog::getColor(
        m_editor->palette().color(QPalette::Text), this, tr("选择字体颜色"));
    if (!color.isValid()) {
        statusBar()->showMessage(tr("已取消字体颜色设置"), 3000);
        return;
    }

    applyTextColor(color);
    statusBar()->showMessage(tr("字体颜色已设置为 %1").arg(color.name()), 4000);
}

void MainWindow::applyBackgroundColor(const QColor &color)
{
    if (!color.isValid())
        return;

    QPalette palette = m_editor->palette();
    palette.setColor(QPalette::Base, color);
    m_editor->setPalette(palette);
}

void MainWindow::chooseBackgroundColor()
{
    const QColor color = QColorDialog::getColor(
        m_editor->palette().color(QPalette::Base), this, tr("选择编辑器背景色"));
    if (!color.isValid()) {
        statusBar()->showMessage(tr("已取消背景色设置"), 3000);
        return;
    }

    applyBackgroundColor(color);
    statusBar()->showMessage(tr("编辑器背景色已设置为 %1").arg(color.name()), 4000);
}

void MainWindow::toggleWordWrap(bool enabled)
{
    m_editor->setLineWrapMode(enabled ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    statusBar()->showMessage(enabled ? tr("已开启自动换行") : tr("已关闭自动换行"), 3000);
}

void MainWindow::toggleLineNumbers(bool enabled)
{
    m_editor->setLineNumbersVisible(enabled);
    statusBar()->showMessage(enabled ? tr("已显示行号") : tr("已隐藏行号"), 3000);
}

void MainWindow::toggleToolBars(bool visible)
{
    const auto toolBars = findChildren<QToolBar *>();
    for (QToolBar *toolBar : toolBars)
        toolBar->setVisible(visible);

    statusBar()->showMessage(visible ? tr("已显示工具栏") : tr("已隐藏工具栏"), 3000);
}

// ---------------------------------------------------------------------------
// 定时自动保存
// ---------------------------------------------------------------------------
void MainWindow::toggleAutoSave(bool enabled)
{
    if (enabled) {
        m_autoSaveTimer->start();
        statusBar()->showMessage(tr("已开启定时自动保存：每 %1 秒一次")
                                     .arg(kAutoSaveIntervalMs / 1000), 4000);
    } else {
        m_autoSaveTimer->stop();
        statusBar()->showMessage(tr("已关闭定时自动保存"), 4000);
    }
    updateAutoSaveState();
}

void MainWindow::autoSave()
{
    if (!m_editor->document()->isModified())
        return;

    // 从未保存过的新文件没有目标路径，自动保存无法进行：只给出提示，不打断编辑
    if (m_filePath.isEmpty()) {
        statusBar()->showMessage(tr("自动保存跳过：文件尚未指定保存位置，请先手动保存一次"), 6000);
        return;
    }

    if (saveFileTo(m_filePath)) {
        statusBar()->showMessage(
            tr("已在 %1 自动保存").arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))),
            5000);
    }
}

void MainWindow::updateAutoSaveState()
{
    m_labelAutoSave->setText(m_autoSaveTimer->isActive()
                                 ? tr("自动保存：%1 秒").arg(kAutoSaveIntervalMs / 1000)
                                 : tr("自动保存：关"));
}

// ---------------------------------------------------------------------------
// 查找与替换
// ---------------------------------------------------------------------------
FindDialog *MainWindow::findDialog()
{
    if (!m_findDialog) {
        m_findDialog = new FindDialog(this);
        connect(m_findDialog, &FindDialog::findNextRequested, this, &MainWindow::findNext);
    }
    return m_findDialog;
}

ReplaceDialog *MainWindow::replaceDialog()
{
    if (!m_replaceDialog) {
        m_replaceDialog = new ReplaceDialog(this);
        connect(m_replaceDialog, &ReplaceDialog::findNextRequested,
                this, &MainWindow::replaceFindNext);
        connect(m_replaceDialog, &ReplaceDialog::replaceRequested, this, &MainWindow::replaceOne);
        connect(m_replaceDialog, &ReplaceDialog::replaceAllRequested, this, &MainWindow::replaceAll);
    }
    return m_replaceDialog;
}

void MainWindow::showFindDialog()
{
    FindDialog *dialog = findDialog();
    const QString selection = m_editor->textCursor().selectedText();
    if (!selection.isEmpty() && !selection.contains(QChar::ParagraphSeparator))
        dialog->setSearchText(selection);

    dialog->show();
    dialog->raise();
    dialog->activateWindow();
    dialog->focusSearchField();
}

void MainWindow::showReplaceDialog()
{
    ReplaceDialog *dialog = replaceDialog();
    const QString selection = m_editor->textCursor().selectedText();
    if (!selection.isEmpty() && !selection.contains(QChar::ParagraphSeparator))
        dialog->setSearchText(selection);

    dialog->show();
    dialog->raise();
    dialog->activateWindow();
    dialog->focusSearchField();
}

void MainWindow::findNext()
{
    findTextFrom(m_findDialog);
}

void MainWindow::replaceFindNext()
{
    findTextFrom(m_replaceDialog);
}

void MainWindow::findTextFrom(QWidget *origin)
{
    QString text;
    bool caseSensitive = false;
    bool wholeWord = false;
    bool backward = false;

    auto *find = qobject_cast<FindDialog *>(origin);
    auto *replace = qobject_cast<ReplaceDialog *>(origin);
    if (find) {
        text = find->searchText();
        caseSensitive = find->caseSensitive();
        wholeWord = find->wholeWord();
        backward = find->backward();
    } else if (replace) {
        text = replace->searchText();
        caseSensitive = replace->caseSensitive();
        wholeWord = replace->wholeWord();
    }

    const auto setStatus = [find, replace](const QString &message, bool ok) {
        if (find)
            find->setStatusText(message, ok);
        if (replace)
            replace->setStatusText(message, ok);
    };

    if (text.isEmpty()) {
        setStatus(tr("请输入要查找的内容"), false);
        return;
    }

    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    if (wholeWord)
        flags |= QTextDocument::FindWholeWords;
    if (backward)
        flags |= QTextDocument::FindBackward;

    QTextDocument *document = m_editor->document();
    const QTextCursor cursor = m_editor->textCursor();
    const int from = backward ? cursor.selectionStart() : cursor.selectionEnd();

    QTextCursor found = document->find(text, from, flags);
    bool wrapped = false;
    if (found.isNull()) {
        // 连续查找：到文件末尾（或开头）后自动回绕，避免“找不到”卡住
        const int edge = backward ? document->characterCount() - 1 : 0;
        found = document->find(text, edge, flags);
        wrapped = !found.isNull();
    }

    if (found.isNull()) {
        setStatus(tr("未找到“%1”").arg(text), false);
        statusBar()->showMessage(tr("查找：未找到“%1”").arg(text), 5000);
        return;
    }

    m_editor->setTextCursor(found);
    m_editor->ensureCursorVisible();

    const int line = found.blockNumber() + 1;
    QString message = tr("已定位到第 %1 行").arg(line);
    if (wrapped)
        message += backward ? tr("（已从文件末尾继续查找）") : tr("（已从文件开头继续查找）");

    setStatus(message, true);
    statusBar()->showMessage(tr("查找：%1").arg(message), 4000);
}

bool MainWindow::selectionMatches(const QString &text, bool caseSensitive, bool wholeWord,
                                  const QTextCursor &cursor) const
{
    if (!cursor.hasSelection())
        return false;

    const QString selected = cursor.selectedText();
    const bool equal = caseSensitive
                           ? (selected == text)
                           : (selected.compare(text, Qt::CaseInsensitive) == 0);
    if (!equal)
        return false;

    if (!wholeWord)
        return true;

    const QString content = m_editor->toPlainText();
    const int start = cursor.selectionStart();
    const int end = cursor.selectionEnd();
    if (start > 0 && isWordCharacter(content.at(start - 1)))
        return false;
    if (end < content.size() && isWordCharacter(content.at(end)))
        return false;
    return true;
}

void MainWindow::replaceOne()
{
    ReplaceDialog *dialog = replaceDialog();
    const QString text = dialog->searchText();
    if (text.isEmpty()) {
        dialog->setStatusText(tr("请输入要查找的内容"), false);
        return;
    }

    QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection()
        && selectionMatches(text, dialog->caseSensitive(), dialog->wholeWord(), cursor)) {
        cursor.insertText(dialog->replacementText());   // 可被“撤销”恢复
        m_editor->setTextCursor(cursor);
        statusBar()->showMessage(tr("替换：已替换 1 处"), 4000);

        replaceFindNext();
        // 替换后继续定位下一处：找到则提示已定位，没有更多匹配项时给出明确结论
        if (m_editor->textCursor().hasSelection())
            dialog->setStatusText(tr("已替换 1 处，已定位到下一个匹配项"), true);
        else
            dialog->setStatusText(tr("已替换 1 处，后面没有更多匹配项"), true);
        return;
    }

    replaceFindNext();
    if (m_editor->textCursor().hasSelection())
        dialog->setStatusText(tr("已定位到匹配项，再次点击“替换”完成替换"), true);
}

void MainWindow::replaceAll()
{
    ReplaceDialog *dialog = replaceDialog();
    const QString text = dialog->searchText();
    if (text.isEmpty()) {
        dialog->setStatusText(tr("请输入要查找的内容"), false);
        return;
    }

    QTextDocument::FindFlags flags;
    if (dialog->caseSensitive())
        flags |= QTextDocument::FindCaseSensitively;
    if (dialog->wholeWord())
        flags |= QTextDocument::FindWholeWords;

    QTextDocument *document = m_editor->document();
    QTextCursor editCursor = m_editor->textCursor();
    editCursor.beginEditBlock();          // 全部替换合并成一次可撤销的操作

    int count = 0;
    QTextCursor found = document->find(text, 0, flags);
    while (!found.isNull()) {
        found.insertText(dialog->replacementText());
        ++count;
        found = document->find(text, found.position(), flags);
    }
    editCursor.endEditBlock();

    if (count == 0) {
        dialog->setStatusText(tr("未找到“%1”，没有做任何替换").arg(text), false);
        statusBar()->showMessage(tr("替换：未找到“%1”").arg(text), 5000);
        return;
    }

    dialog->setStatusText(tr("已完成全部替换，共替换 %1 处").arg(count), true);
    statusBar()->showMessage(tr("替换：共替换 %1 处").arg(count), 6000);
}

// ---------------------------------------------------------------------------
// 状态栏与标题栏
// ---------------------------------------------------------------------------
void MainWindow::updateStatusBar()
{
    const QPair<int, int> position = m_editor->cursorLineColumn();
    m_labelPosition->setText(tr("行 %1，列 %2").arg(position.first).arg(position.second));
    m_labelChars->setText(tr("字符数 %1").arg(m_editor->toPlainText().size()));

    const bool modified = m_editor->document()->isModified();
    m_labelModified->setText(modified ? tr("● 未保存") : tr("✓ 已保存"));
    m_labelModified->setStyleSheet(modified
                                       ? QStringLiteral("padding: 0 8px; color: #c0392b;")
                                       : QStringLiteral("padding: 0 8px; color: #1a7f37;"));

    updateAutoSaveState();
}

void MainWindow::updateWindowTitle()
{
    setWindowModified(m_editor->document()->isModified());
    setWindowTitle(tr("%1[*] - 简易文本编辑器").arg(displayFileName()));
}

void MainWindow::showAboutDialog()
{
    AboutDialog dialog(this);
    dialog.exec();
}
