# -*- coding: utf-8 -*-
"""按实验报告模板生成《实验4-多线程程序设计》完成稿。

做法与实验1~3一致：
  1. 以任务书模板 docx 为底稿，保留封面、基本信息表与“实验目标/实验条件/实验内容”；
  2. 把“实验步骤及结果：”之后的占位内容整体替换为本次实验的真实过程；
  3. 截图统一裁边、缩放后插入；代码块从工程源文件中按标记抽取，保证与提交的代码一致；
  4. 生成后重新打开文档，校验段落数、图片数与关键文字。
"""

import os
import subprocess

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Inches, Pt, RGBColor
from PIL import Image

ROOT = r"D:\1-dgut\QT"
LAB = os.path.join(ROOT, "实验4")
PROJECT = os.path.join(LAB, "ChatRoom")
TEMPLATE = os.path.join(LAB, "实验4-多线程程序设计_2026秋.docx")
OUTPUT = os.path.join(LAB, "实验4-多线程程序设计_2026秋-完成.docx")
SHOTS = os.path.join(LAB, "screenshots")
FIGDIR = os.path.join(LAB, "报告插图")

BODY_FONT = "宋体"
CODE_FONT = "Consolas"
BODY_SIZE = 12
CODE_SIZE = 9

# 代码块第一行（注释）作为定位标记；FORCE_BREAK 里的块会在前面强制分页，
# 避免一段代码被分页切成两半（Word 的 keepLines / cantSplit 在表格行里不生效）。
FORCE_BREAK = set()
BLOCK_INFO = {}

# 图片与图题如果被分到两页会很难看，这里同样记录图题位置，必要时整块挪到下一页
FORCE_FIGURE_BREAK = set()
FIGURE_INFO = {}


# ---------------------------------------------------------------------------
# 截图准备
# ---------------------------------------------------------------------------
def prepare_images():
    os.makedirs(FIGDIR, exist_ok=True)
    prepared = {}
    for name in sorted(os.listdir(SHOTS)):
        if not name.lower().endswith(".png"):
            continue
        source = os.path.join(SHOTS, name)
        image = Image.open(source).convert("RGB")
        width, height = image.size
        if width > 1200:
            image = image.crop((10, 12, width - 10, height - 10))
        if image.width > 1600:
            ratio = 1600 / image.width
            image = image.resize((1600, int(image.height * ratio)), Image.LANCZOS)
        destination = os.path.join(FIGDIR, name)
        image.save(destination, "PNG", optimize=True)
        prepared[name] = destination
    return prepared


# ---------------------------------------------------------------------------
# docx 基础工具
# ---------------------------------------------------------------------------
def _set_run_font(run, name, size, bold=False, color=None, east_asia=None):
    run.font.name = name
    run.font.size = Pt(size)
    run.font.bold = bold
    if color is not None:
        run.font.color.rgb = color
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn("w:rFonts"))
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.insert(0, rfonts)
    rfonts.set(qn("w:ascii"), name)
    rfonts.set(qn("w:hAnsi"), name)
    rfonts.set(qn("w:eastAsia"), east_asia or name)


_PPR_AFTER_PBDR = (
    "w:shd", "w:tabs", "w:suppressAutoHyphens", "w:kinsoku", "w:wordWrap",
    "w:overflowPunct", "w:topLinePunct", "w:autoSpaceDE", "w:autoSpaceDN",
    "w:bidi", "w:adjustRightInd", "w:snapToGrid", "w:spacing", "w:ind",
    "w:contextualSpacing", "w:mirrorIndents", "w:suppressOverlap", "w:jc",
    "w:textDirection", "w:textAlignment", "w:textboxTightWrap", "w:outlineLvl",
    "w:divId", "w:cnfStyle", "w:rPr", "w:sectPr", "w:pPrChange",
)
_PPR_AFTER_SHD = _PPR_AFTER_PBDR[1:]


def add_body(cell, text, space_before=0, space_after=6, indent_cm=0.0, size=BODY_SIZE,
             align=WD_ALIGN_PARAGRAPH.JUSTIFY):
    paragraph = cell.add_paragraph()
    fmt = paragraph.paragraph_format
    fmt.alignment = align
    fmt.line_spacing = 1.5
    fmt.space_before = Pt(space_before)
    fmt.space_after = Pt(space_after)
    fmt.first_line_indent = Cm(0)
    fmt.left_indent = Cm(indent_cm)
    run = paragraph.add_run(text)
    _set_run_font(run, BODY_FONT, size)
    return paragraph


def add_bullet(cell, text, size=BODY_SIZE):
    paragraph = cell.add_paragraph()
    fmt = paragraph.paragraph_format
    fmt.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    fmt.line_spacing = 1.5
    fmt.space_before = Pt(0)
    fmt.space_after = Pt(3)
    fmt.left_indent = Cm(0.8)
    fmt.first_line_indent = Cm(-0.4)
    run = paragraph.add_run("● " + text)
    _set_run_font(run, BODY_FONT, size)
    return paragraph


def add_heading(cell, text, level=1):
    paragraph = cell.add_paragraph()
    fmt = paragraph.paragraph_format
    fmt.alignment = WD_ALIGN_PARAGRAPH.LEFT
    fmt.space_before = Pt(14 if level == 1 else 9)
    fmt.space_after = Pt(6 if level == 1 else 4)
    fmt.line_spacing = 1.35
    fmt.keep_with_next = True
    run = paragraph.add_run(text)
    if level == 1:
        _set_run_font(run, BODY_FONT, 13.5, bold=True, color=RGBColor(0x1F, 0x3A, 0x68))
    else:
        _set_run_font(run, BODY_FONT, 12, bold=True)
    return paragraph


def add_code(cell, code):
    """代码块放在单格嵌套表格里：行不跨页，整块代码不会被切到两页。"""
    lines = [line for line in code.splitlines() if line.strip()]
    key = lines[0].replace(" ", "").replace("\t", "")[:40]
    # 用块尾一行有辨识度的代码判断代码块是否被分页切开（纯 "}" 不具辨识度，往前找）
    tail = ""
    for line in reversed(lines):
        candidate = line.strip().replace(" ", "")
        if len(candidate) > 6:
            tail = candidate[:32]
            break
    BLOCK_INFO[key] = (len(lines), tail)

    if key in FORCE_BREAK:
        breaker = cell.add_paragraph()
        breaker.paragraph_format.page_break_before = True
        breaker.paragraph_format.space_before = Pt(0)
        breaker.paragraph_format.space_after = Pt(0)
        breaker.paragraph_format.line_spacing = 1.0
        _set_run_font(breaker.add_run(""), BODY_FONT, 1)

    wrapper = cell.add_table(rows=1, cols=1)
    wrapper.autofit = False

    tr_pr = wrapper.rows[0]._tr.get_or_add_trPr()
    cant_split = OxmlElement("w:cantSplit")
    cant_split.set(qn("w:val"), "true")
    tr_pr.append(cant_split)

    tbl_pr = wrapper._tbl.tblPr
    borders = OxmlElement("w:tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        element = OxmlElement(f"w:{edge}")
        element.set(qn("w:val"), "single")
        element.set(qn("w:sz"), "4")
        element.set(qn("w:space"), "0")
        element.set(qn("w:color"), "D8E0EA")
        borders.append(element)
    tbl_pr.insert_element_before(borders, "w:shd", "w:tblLayout", "w:tblCellMar", "w:tblLook")

    width = Inches(6.9)
    wrapper.columns[0].width = width
    code_cell = wrapper.rows[0].cells[0]
    code_cell.width = width

    tc_pr = code_cell._tc.get_or_add_tcPr()
    shading = OxmlElement("w:shd")
    shading.set(qn("w:val"), "clear")
    shading.set(qn("w:color"), "auto")
    shading.set(qn("w:fill"), "F6F8FA")
    tc_pr.append(shading)
    margins = OxmlElement("w:tcMar")
    for edge, value in (("top", "70"), ("left", "110"), ("bottom", "70"), ("right", "110")):
        element = OxmlElement(f"w:{edge}")
        element.set(qn("w:w"), value)
        element.set(qn("w:type"), "dxa")
        margins.append(element)
    tc_pr.append(margins)

    paragraph = code_cell.paragraphs[0]
    fmt = paragraph.paragraph_format
    fmt.alignment = WD_ALIGN_PARAGRAPH.LEFT
    fmt.line_spacing = 1.0
    fmt.space_before = Pt(0)
    fmt.space_after = Pt(0)

    run = paragraph.add_run(code)
    _set_run_font(run, CODE_FONT, CODE_SIZE, color=RGBColor(0x1B, 0x27, 0x33), east_asia="宋体")

    spacer = cell.add_paragraph()
    spacer.paragraph_format.space_before = Pt(0)
    spacer.paragraph_format.space_after = Pt(0)
    spacer.paragraph_format.line_spacing = 1.0
    spacer_run = spacer.add_run("")
    _set_run_font(spacer_run, BODY_FONT, 6)
    return paragraph


def add_figure(cell, image_path, caption, width_in=6.4):
    key = caption.replace(" ", "")[:10]
    FIGURE_INFO[key] = True
    if key in FORCE_FIGURE_BREAK:
        breaker = cell.add_paragraph()
        breaker.paragraph_format.page_break_before = True
        breaker.paragraph_format.space_before = Pt(0)
        breaker.paragraph_format.space_after = Pt(0)
        breaker.paragraph_format.line_spacing = 1.0
        _set_run_font(breaker.add_run(""), BODY_FONT, 1)

    paragraph = cell.add_paragraph()
    fmt = paragraph.paragraph_format
    fmt.alignment = WD_ALIGN_PARAGRAPH.CENTER
    fmt.space_before = Pt(6)
    fmt.space_after = Pt(2)
    fmt.line_spacing = 1.0
    fmt.keep_with_next = True
    paragraph.add_run().add_picture(image_path, width=Inches(width_in))

    cap = cell.add_paragraph()
    cap_fmt = cap.paragraph_format
    cap_fmt.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cap_fmt.space_before = Pt(0)
    cap_fmt.space_after = Pt(10)
    cap_fmt.line_spacing = 1.0
    run = cap.add_run(caption)
    _set_run_font(run, BODY_FONT, 10, color=RGBColor(0x59, 0x59, 0x59))
    return paragraph


def add_table(cell, headers, rows, widths_in, caption=None, font_size=9.0):
    if caption:
        cap = cell.add_paragraph()
        cap_fmt = cap.paragraph_format
        cap_fmt.alignment = WD_ALIGN_PARAGRAPH.CENTER
        cap_fmt.space_before = Pt(8)
        cap_fmt.space_after = Pt(3)
        cap_fmt.line_spacing = 1.0
        cap_fmt.keep_with_next = True
        run = cap.add_run(caption)
        _set_run_font(run, BODY_FONT, 10, color=RGBColor(0x59, 0x59, 0x59))

    table = cell.add_table(rows=len(rows) + 1, cols=len(headers))
    table.style = "Table Grid"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False

    tbl_pr = table._tbl.tblPr
    header_row = table.rows[0]._tr.get_or_add_trPr()
    repeat = OxmlElement("w:tblHeader")
    repeat.set(qn("w:val"), "true")
    header_row.append(repeat)

    def fill(cell_obj, text, bold=False, align=WD_ALIGN_PARAGRAPH.LEFT):
        paragraph = cell_obj.paragraphs[0]
        paragraph.paragraph_format.alignment = align
        paragraph.paragraph_format.line_spacing = 1.15
        paragraph.paragraph_format.space_before = Pt(2)
        paragraph.paragraph_format.space_after = Pt(2)
        run = paragraph.add_run(text)
        _set_run_font(run, BODY_FONT, font_size, bold=bold)

    for col, header in enumerate(headers):
        fill(table.rows[0].cells[col], header, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER)
    for row_index, row in enumerate(rows, start=1):
        for col, text in enumerate(row):
            fill(table.rows[row_index].cells[col], text)

    for col, width in enumerate(widths_in):
        table.columns[col].width = Inches(width)
    for row in table.rows:
        for col_index, width in enumerate(widths_in):
            row.cells[col_index].width = Inches(width)

    trailing = cell.paragraphs[-1]
    trailing.paragraph_format.space_before = Pt(0)
    trailing.paragraph_format.space_after = Pt(4)
    trailing.paragraph_format.line_spacing = 1.0
    ppr = trailing._p.get_or_add_pPr()
    rpr = OxmlElement("w:rPr")
    sz = OxmlElement("w:sz")
    sz.set(qn("w:val"), "4")
    rpr.append(sz)
    ppr.append(rpr)
    return table


# ---------------------------------------------------------------------------
# 代码抽取：按首尾标记从真实源文件中截取片段，避免报告与代码不一致
# ---------------------------------------------------------------------------
def code_snippet(relative_path, start_marker, end_marker, comment=None, max_lines=42):
    path = os.path.join(PROJECT, relative_path)
    with open(path, encoding="utf-8") as handle:
        lines = handle.read().splitlines()

    start = next((i for i, line in enumerate(lines) if start_marker in line), None)
    if start is None:
        raise RuntimeError(f"{relative_path} 中未找到起始标记 {start_marker}")

    end = None
    for i in range(start + 1, len(lines)):
        if end_marker in lines[i]:
            end = i
            break
    if end is None:
        raise RuntimeError(f"{relative_path} 中未找到结束标记 {end_marker}")
    if end - start > max_lines:
        raise RuntimeError(
            f"{relative_path} 代码片段过长（{end - start + 1} 行），检查结束标记：{end_marker}")

    # 9pt 等宽字体下超过 92 个字符就会折行，折行后代码块很难看，这里提前拦下来
    for offset, line in enumerate(lines[start:end + 1], start=start + 1):
        if len(line.expandtabs(4)) > 92:
            raise RuntimeError(f"{relative_path}:{offset} 这一行过长（{len(line)} 字符），先拆行再生成报告")

    snippet_lines = [line.replace("\t", "    ") for line in lines[start:end + 1]]

    # 片段常常在代码块中间截断，这里按花括号差补齐收尾，保证贴出来的代码可以独立阅读
    depth = 0
    for line in snippet_lines:
        depth += line.count("{") - line.count("}")
    indent = len(snippet_lines[0]) - len(snippet_lines[0].lstrip())
    for level in range(depth - 1, -1, -1):
        snippet_lines.append(" " * (indent + 4 * level) + "}")

    snippet = "\n".join(snippet_lines)
    if comment:
        snippet = comment + "\n" + snippet
    return snippet


def git_log_text():
    try:
        result = subprocess.run(
            ["git", "-C", ROOT, "log", "--oneline", "--decorate", "-n", "8", "--", "实验4"],
            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30,
        )
        if result.returncode == 0:
            return result.stdout.strip()
    except Exception as exc:  # noqa: BLE001
        print("git log 读取失败:", exc)
    return ""


# ---------------------------------------------------------------------------
def build(prepared):
    document = Document(TEMPLATE)

    table = document.tables[0]
    info = {(1, 1): "刘梓敬", (1, 3): "2024414290421", (1, 5): "软件四班",
            (2, 3): "2026-12-07"}
    for (row, col), value in info.items():
        cell = table.rows[row].cells[col]
        paragraph = cell.paragraphs[0]
        if not paragraph.runs:
            paragraph.add_run("")
        paragraph.runs[0].text = value
        _set_run_font(paragraph.runs[0], BODY_FONT, 10)

    # 学期改为本学期
    for paragraph in document.paragraphs[:6]:
        if "2024" in paragraph.text:
            text = paragraph.text.replace("2024年秋季", "2026年秋季")
            for extra in paragraph.runs[1:]:
                extra.text = ""
            if paragraph.runs:
                paragraph.runs[0].text = text

    body_cell = table.rows[4].cells[0]

    # 软件条件改为本机实际环境
    for paragraph in body_cell.paragraphs:
        if paragraph.text.startswith("软件条件"):
            paragraph.runs[0].text = (
                "软件条件：Qt 6.7.2（MinGW 11.2.0 64 位编译套件）、Qt Creator 20.0.1、"
                "Git 2.55、Windows 11"
            )
            for run in paragraph.runs[1:]:
                run.text = ""

    # 在参考资料末尾补源码仓库地址
    from docx.text.paragraph import Paragraph

    last_reference = None
    for paragraph in body_cell.paragraphs:
        if paragraph.text.strip().startswith("https://www.bogotobogo.com"):
            last_reference = paragraph
            break
    if last_reference is not None:
        new_element = OxmlElement("w:p")
        last_reference._p.addnext(new_element)
        repo_paragraph = Paragraph(new_element, last_reference._parent)
        repo_paragraph.style = last_reference.style
        repo_format = repo_paragraph.paragraph_format
        repo_format.line_spacing = 1.5
        repo_format.space_before = Pt(0)
        repo_format.space_after = Pt(0)
        repo_run = repo_paragraph.add_run(
            "源码仓库：https://github.com/zi-67/QtCourse （实验4/ChatRoom 目录）")
        _set_run_font(repo_run, BODY_FONT, BODY_SIZE)

    # 删除“实验步骤及结果”之后的模板提示内容
    paragraphs = body_cell.paragraphs
    start = None
    for index, paragraph in enumerate(paragraphs):
        if paragraph.text.strip().startswith("实验步骤及结果"):
            start = index
            break
    if start is None:
        raise RuntimeError("模板中未找到“实验步骤及结果”段落")
    for paragraph in paragraphs[start + 1:]:
        paragraph._p.getparent().remove(paragraph._p)

    figures = [0]
    tables = [0]

    def fig(shot, caption, width=5.6):
        figures[0] += 1
        add_figure(body_cell, prepared[shot], f"图 4-{figures[0]}  {caption}", width)

    def tbl(headers, rows, widths, caption, font_size=9.0):
        tables[0] += 1
        add_table(body_cell, headers, rows, widths, f"表 4-{tables[0]}  {caption}", font_size)

    # =====================================================================
    add_heading(body_cell, "一、实验环境与工程结构", 1)
    add_body(body_cell,
             "本实验按要求创建 subdirs 工程：根工程 chatroom.pro 只负责组织子目录，"
             "server 与 client 是两个独立的 Qt Widgets 应用程序，common 目录放双方共用的协议与样式，"
             "tools/shots 是用于批量截图与录屏的演示程序。编译后得到 chatserver.exe 与 chatclient.exe，"
             "先启动服务器、再启动任意多个客户端即可聊天。完整源码位于仓库的 实验4/ChatRoom 目录。")

    tbl(["文件", "类型", "职责"],
        [["chatroom.pro", "subdirs 工程", "组织 server 与 client 两个子工程"],
         ["common/chatprotocol.h", "协议", "长度前缀封包、粘包处理、各类 JSON 消息的构造"],
         ["common/chatstyle.h", "样式", "白底、细边框、单一强调色的极简 QSS"],
         ["server/chatserver.*", "服务器核心", "监听端口、维护在线名单、广播、私聊转发、日志"],
         ["server/clientworker.*", "线程池任务", "一个连接一个工作线程，独占套接字收发"],
         ["server/serverwindow.*", "服务器界面", "启停按钮、在线用户列表、带时间戳的日志"],
         ["client/chatclient.*", "客户端通信", "非阻塞 QTcpSocket、断线与超时处理"],
         ["client/clientwindow.*", "客户端界面", "登录页与聊天页的堆栈切换、消息与用户列表"],
         ["tools/shots/demo.cpp", "演示程序", "同一进程内驱动 1 个服务器 + 3 个客户端，生成截图与录屏"]],
        [1.75, 1.2, 3.55], "工程文件与职责划分")

    add_body(body_cell,
             "双方约定了一套很小的 JSON 协议：TCP 上先发 4 字节大端长度，再发 JSON 文本。"
             "之所以不直接发 JSON 字符串，是因为 TCP 是字节流，没有消息边界，"
             "两次 send 可能被合并成一次 read，一条消息也可能被拆成两半。")
    tbl(["type", "方向", "主要字段", "说明"],
        [["login", "客户端 → 服务器", "name", "登录请求，昵称即用户标识"],
         ["login_ok", "服务器 → 客户端", "name, users[]", "登录成功，回送当前在线名单"],
         ["login_fail", "服务器 → 客户端", "reason", "昵称为空或重复时拒绝"],
         ["chat", "客户端 → 服务器", "text", "发送广播消息"],
         ["chat", "服务器 → 全部", "from, text, time", "广播投递，服务器补上发送者与时间"],
         ["private", "客户端 → 服务器", "to, text", "私聊请求"],
         ["private", "服务器 → 双方", "from, to, text, time", "私聊投递，发送者同时收到回显"],
         ["system", "服务器 → 全部", "text, time", "加入 / 退出等系统提示"],
         ["userlist", "服务器 → 全部", "users[]", "在线名单变化后广播"],
         ["quit", "客户端 → 服务器", "(无)", "主动退出，服务器据此区分正常退出与异常断开"]],
        [1.0, 1.5, 1.9, 2.2], "聊天室 JSON 协议", 8.8)

    # =====================================================================
    add_heading(body_cell, "二、设计初步 UI", 1)
    add_body(body_cell,
             "界面沿用实验3的极简风格：白底、1 像素细边框、只有一种蓝色强调色，不用阴影、渐变和装饰图标。"
             "服务器窗口顶部一行放标题、运行状态、监听端口和启停按钮，中间左侧是在线用户列表、右侧是等宽字体的服务器日志，"
             "底部状态栏始终显示“监听端口 + 当前在线人数”，让人一眼看出服务器处于什么状态。")
    fig("01_server_started.png", "服务器页：未连接时明确显示“监听中 · 端口 8888”")
    add_body(body_cell,
             "客户端用 QStackedWidget 分成两页：登录页是一张居中卡片，填服务器地址、端口和昵称；"
             "聊天页左侧是消息区，右侧是在线用户列表（自己后面带 *），底部是输入框、"
             "“仅私聊选中用户”复选框与发送、退出按钮。连接失败、登录失败、服务器断开都在登录卡片里用红框提示，"
             "不需要用户去猜状态。")
    fig("02_client_login.png", "客户端登录页：地址、端口、昵称与提示信息")
    fig("05_client_three_users.png", "聊天页：消息区、在线用户（自己带 *）与输入区")

    # =====================================================================
    add_heading(body_cell, "三、实现基本槽函数原型及辅助调试功能", 1)
    add_body(body_cell,
             "程序的结构是“事件驱动 + 信号槽”：网络层只负责收发字节，界面层只负责显示，"
             "两者通过信号连接，任何一处都不做 while 轮询等待。主要连接关系如下表。")
    tbl(["信号", "槽 / 处理位置", "作用"],
        [["QTcpServer::newConnection（被 PoolServer 重写的 incomingConnection）",
          "ChatServer 内部 lambda", "把新连接的套接字描述符交给线程池"],
         ["ClientWorker::frameReceived", "ChatServer::handleFrame", "线程池线程 → 主线程，投递收到的 JSON"],
         ["ClientWorker::sessionClosed", "ChatServer::handleClosed", "连接结束，更新在线名单并广播"],
         ["ChatServer::logMessage", "ServerWindow::onLogMessage", "把日志写进界面（带时间戳）"],
         ["ChatServer::usersChanged", "ServerWindow::onUsersChanged", "刷新在线用户列表与人数"],
         ["QTcpSocket::connected / readyRead / disconnected", "ChatClient 对应槽", "客户端收发与断线处理"],
         ["QPushButton::clicked", "各窗口的槽函数", "启动/停止服务器、连接、发送、退出"]],
        [2.6, 1.9, 2.1], "主要信号槽连接", 8.8)
    add_body(body_cell,
             "调试辅助主要有三处：服务器日志统一带“时:分:秒”，每条连接带编号（#1、#2…），"
             "结束时明确写出是“正常退出”还是“异常断开”；状态栏同步显示端口与在线人数；"
             "演示程序还会把每一步之后的用户列表写进“演示数据/测试日志.txt”，用数据核对界面显示。"
             "这三处输出在排查“用户列表不一致”“广播重复”这类问题时非常关键。")
    add_code(body_cell, code_snippet(
        "server/serverwindow.cpp",
        "void ServerWindow::onLogMessage",
        "m_log->appendPlainText",
        comment="// server/serverwindow.cpp：统一日志格式"))
    fig("06_server_three_clients.png", "服务器日志：3 条连接分别由线程池处理，在线 3 人")

    # =====================================================================
    add_heading(body_cell, "四、服务器端基本通讯实现", 1)
    add_body(body_cell,
             "服务器的监听套接字在主线程，但“每个客户端的套接字”不在主线程。"
             "QTcpServer 默认会在主线程里为每个新连接 new 一个 QTcpSocket，这样后续读写都要挤在主线程里，"
             "客户端一多界面就会卡。因此这里重写了 incomingConnection()，只把套接字描述符（qintptr）交出去，"
             "由线程池中的 ClientWorker 接管。")
    add_code(body_cell, code_snippet(
        "server/chatserver.cpp",
        "class ChatServer::PoolServer : public QTcpServer",
        "};",
        comment="// server/chatserver.cpp：重写 incomingConnection，主线程不创建套接字对象"))
    add_body(body_cell,
             "线程分工可以概括成三条，这也是报告里必须能说清楚的部分：")
    add_bullet(body_cell,
               "线程池工作线程：ClientWorker::run() 里创建 QTcpSocket，"
               "setSocketDescriptor() 接管描述符，此后 read / write / waitForReadyRead 只在该线程发生；")
    add_bullet(body_cell,
               "服务器主线程：只维护“连接编号 → 昵称”的哈希表与广播逻辑，"
               "要发消息时调用 worker->postMessage()，把报文放进加锁队列，绝不直接碰套接字；")
    add_bullet(body_cell,
               "跨线程通信：工作线程收到完整 JSON 后用 QueuedConnection 发 frameReceived 信号回主线程；"
               "主线程 → 工作线程走的是互斥锁保护的发送队列。")
    add_code(body_cell, code_snippet(
        "server/chatserver.cpp",
        "connect(m_server, &PoolServer::descriptorReady",
        "});",
        comment="// server/chatserver.cpp：新连接交给线程池，信号一律用 QueuedConnection"))
    add_body(body_cell,
             "线程池上限设为 16，连接数超过时新连接排队等待，不会无限创建线程；"
             "客户端主动退出时 worker 会在 10 ms 的轮询周期内发现停止标志并断开套接字。"
             "服务器停止时先把监听关掉、再逐个 requestStop()，最后清空在线名单并广播空列表。")
    add_code(body_cell, code_snippet(
        "server/chatserver.cpp",
        "void ChatServer::stop()",
        "log(QStringLiteral(\"服务器已停止\"));",
        comment="// server/chatserver.cpp：停止服务器"))

    # =====================================================================
    add_heading(body_cell, "五、客户端基本通讯实现", 1)
    add_body(body_cell,
             "客户端只有一个 QTcpSocket，全部走信号槽：connectToHost() 之后立刻返回，"
             "连接成功时 connected 信号触发登录，收到数据时 readyRead 里读出来交给 FrameReader 拆包，"
             "断线时 disconnected 里给出提示。整个过程没有任何 waitForConnected / waitForReadyRead，"
             "所以拖动窗口、输入文字都不会被阻塞。")
    add_code(body_cell, code_snippet(
        "client/chatclient.cpp",
        "void ChatClient::connectToServer",
        "m_connectTimer->start();",
        comment="// client/chatclient.cpp：非阻塞连接，同时启动 5 秒超时计时器"))
    add_code(body_cell, code_snippet(
        "client/chatclient.cpp",
        "void ChatClient::onReadyRead",
        "emit frameReceived(object);",
        comment="// client/chatclient.cpp：读到字节后拆包，逐条交给界面"))
    add_body(body_cell,
             "连接失败与断线是这里最容易被忽略的两件事：目标端口没人监听时，"
             "socket 的 errorOccurred 会给出 ConnectionRefusedError，程序把英文错误翻译成"
             "“连接被拒绝：127.0.0.1:9999 没有程序监听”；地址不通时 5 秒超时定时器兜底，"
             "不会一直停在“正在连接…”。服务器关闭时 disconnected 触发，客户端自动退回登录页并提示原因。")
    fig("03_client_a_joined.png", "张三登录成功：标题显示昵称，右上角显示已连接地址")
    fig("04_client_b_joined.png", "李四登录：先收到 login_ok，再收到 userlist，列表变 2 人")

    # =====================================================================
    add_heading(body_cell, "六、服务器端解析 JSON 数据", 1)
    add_body(body_cell,
             "封包格式是“4 字节长度 + JSON 文本”。发送时把 JSON 压成紧凑格式，写长度时按大端序拆成 4 个字节；"
             "接收时先看缓冲区够不够 4 字节，再按长度判断整包是否到齐，不够就等下一次 readyRead，够就切出来解析。"
             "同时限制单包不超过 1 MB，长度字段非法时直接断开，避免被畸形报文拖垮。")
    add_code(body_cell, code_snippet(
        "common/chatprotocol.h",
        "inline QByteArray encode",
        "return frame;",
        comment="// common/chatprotocol.h：把 JSON 封成“长度 + 内容”的帧"))
    add_code(body_cell, code_snippet(
        "common/chatprotocol.h",
        "bool feed(const QByteArray &data",
        "return true;",
        comment="// common/chatprotocol.h：粘包 / 半包处理"))
    add_body(body_cell,
             "服务器收到不同类型就分派给不同处理函数：login 做昵称校验与去重，chat 补上发送者和时间后广播，"
             "private 找到目标连接的编号后只发给目标并回显给发送者，quit 标记为正常退出。"
             "所有回包都不在主线程直接写套接字，而是塞进对应 worker 的队列。")
    add_code(body_cell, code_snippet(
        "server/chatserver.cpp",
        "void ChatServer::handleLogin",
        "pushUserList();",
        comment="// server/chatserver.cpp：登录成功 → 回 login_ok → 广播 system → 广播 userlist"))
    fig("07_broadcast_sender.png", "张三广播：服务器补充 from 与 time 后转发给所有人")
    fig("08_broadcast_receiver.png", "王五视角：同一条广播只出现一次，没有重复也没有遗漏")

    # =====================================================================
    add_heading(body_cell, "七、客户端 JSON 解析及用户列表处理", 1)
    add_body(body_cell,
             "客户端把每条 JSON 按 type 分派：login_ok 切到聊天页并初始化列表，userlist 刷新在线名单，"
             "system 显示灰色系统提示，chat 显示“时间 发送者：内容”，private 用棕色标出 [私聊] 并注明收发方向。"
             "用户列表里自己的名字后面加 *，方便在多个客户端之间区分身份。")
    add_code(body_cell, code_snippet(
        "client/clientwindow.cpp",
        "if (type == QLatin1String(\"userlist\")) {",
        "statusBar()->showMessage(QStringLiteral(\"在线 %1 人\").arg(users.size()));",
        comment="// client/clientwindow.cpp：userlist 只需要刷新列表，不追加聊天内容"))
    add_code(body_cell, code_snippet(
        "client/clientwindow.cpp",
        "void ClientWindow::updateUsers",
        "m_userCount->setText",
        comment="// client/clientwindow.cpp：列表项同时保存显示名与真实昵称"))
    add_body(body_cell,
             "列表项用 Qt::UserRole 存真实昵称，显示时才决定要不要加 *，这样“私聊给选中用户”取到的永远是干净的名字，"
             "不会因为显示名里带了星号而找不到人。用户列表只由服务器推送的 userlist 驱动，"
             "客户端自己不做增删，避免出现“各看各的名单”。")
    fig("09_private_receiver.png", "张三收到李四的私聊：只出现在收件人窗口，第三人看不到")
    fig("10_private_sender.png", "李四发件侧的回显：[私聊 → 张三]，便于确认送达对象")

    # =====================================================================
    add_heading(body_cell, "八、处理客户退出及多客户端用户列表问题", 1)
    add_body(body_cell,
             "退出分两种。正常退出时客户端先发 quit 再断开，服务器把这个连接记进 m_graceful，"
             "日志写“发送退出请求（quit）→ 连接结束（正常退出）”；"
             "客户端进程被杀时不会有 quit，服务器只能从读写出错发现，日志写“连接结束（异常断开：对端直接关闭了连接，没有收到 quit）”。"
             "两种情况都会执行同一段收尾逻辑：删掉昵称、广播 system、广播新的 userlist。")
    add_code(body_cell, code_snippet(
        "server/chatserver.cpp",
        "void ChatServer::handleClosed",
        "pushUserList();",
        comment="// server/chatserver.cpp：连接结束统一收尾，正常/异常在日志里区分"))
    add_body(body_cell,
             "之所以要单独记录 m_graceful，是因为只看 socket 的错误码分不清“点了退出”和“进程被杀”——"
             "两种情况在服务器看来都是对端关闭。用“有没有收到 quit”来判断，日志才有分析价值，"
             "也才能在报告里说明某一类异常是怎么被发现的。")
    fig("11_after_leave.png", "王五主动退出后，张三的列表立即变为 2 人")
    fig("12_server_leave_log.png", "服务器日志：quit → 正常退出 → 在线 2 人")
    fig("13_server_abnormal.png", "李四异常断开：日志记为异常断开，服务器进程未受影响")
    fig("14_client_after_drop.png", "异常断开后张三的列表只剩自己，没有留下“幽灵用户”")
    fig("15_server_stopped.png", "停止服务器：状态变“已停止”，在线列表清空")
    fig("16_client_server_down.png", "服务器停止后客户端立刻提示“服务器已断开连接”")

    # =====================================================================
    add_heading(body_cell, "九、GitHub 日志", 1)
    add_body(body_cell,
             "代码、截图、测试视频与报告都提交到 https://github.com/zi-67/QtCourse 的 实验4 目录，"
             "提交按“工程 → 截图与视频 → 报告”分步书写：")
    add_code(body_cell, git_log_text() or "（未能读取 git 日志）")

    # =====================================================================
    add_heading(body_cell, "十、测试结果", 1)
    add_body(body_cell,
             "测试视频“实验4测试视频.mp4”随报告一起提交，时长约 1 分 14 秒。视频把服务器与 3 个客户端拼成 2×2 画面，"
             "一次连续演示：启动服务器 → 张三、李四、王五依次登录 → 张三广播 → 李四私聊张三 → "
             "王五主动退出 → 李四异常断开 → 停止服务器 → 连接失败，每一步都有字幕说明，"
             "能同时看到服务器日志与各客户端列表的变化。")
    add_body(body_cell,
             "自动化驱动在每一步之后把用户列表写入“演示数据/测试日志.txt”，下表的结果均可在该日志与截图之间逐一对照。")
    tbl(["编号", "测试场景", "操作", "预期", "实际结果"],
        [["T1", "3 个客户端同时在线", "三个不同昵称依次登录", "三端列表均为 3 人且顺序一致",
          "通过：日志记录 张三* / 李四 / 王五，人数 3"],
         ["T2", "广播不重不漏", "张三发送一条消息", "其余两端各收到且只收到 1 条",
          "通过：王五窗口只有 1 条，服务器日志 1 条广播"],
         ["T3", "私聊中转", "李四私聊张三", "仅张三收到，王五收不到", "通过：王五窗口无私聊内容"],
         ["T4", "客户端主动退出", "王五点退出", "其余两端列表变 2 人，日志记正常退出",
          "通过：列表 张三* / 李四，日志“正常退出”"],
         ["T5", "客户端异常断开", "直接 abort 模拟进程被杀", "服务器不崩溃，列表变 1 人",
          "通过：日志“异常断开”，服务器继续服务"],
         ["T6", "服务器停止", "点停止服务器", "在线清空，客户端提示断开",
          "通过：客户端退回登录页并红字提示"],
         ["T7", "连接失败", "连接 127.0.0.1:9999", "明确提示端口无人监听",
          "通过：提示“连接被拒绝：127.0.0.1:9999 没有程序监听”"],
         ["T8", "昵称重复", "两个客户端都用“张三”登录", "后登录者被拒绝且不影响先登录者",
          "通过：返回 login_fail，先登录者继续正常聊天"]],
        [0.5, 1.45, 1.6, 1.75, 1.9], "多客户端与异常场景测试用例", 8.4)
    fig("17_connect_failed.png", "T7：目标端口无人监听时的提示，按钮恢复可用以便重试")

    # =====================================================================
    add_heading(body_cell, "十一、AI 辅助开发过程记录", 1)
    add_body(body_cell,
             "问题：服务器要同时处理多个客户端，最初把 QTcpSocket 全部放在主线程，"
             "3 个客户端连续快速发消息时窗口明显卡顿，而且广播是逐个同步写，一个慢客户端会拖住所有人。")
    add_body(body_cell,
             "提示词（节选）：“Qt6 的 QTcpServer 如何用 QThreadPool 处理多个客户端连接？"
             "要求每个连接的读写不在主线程，广播要线程安全，给出可直接编译的写法。”")
    add_body(body_cell,
             "AI 给出的方案：重写 QTcpServer::incomingConnection() 拿到描述符，"
             "交给 QThreadPool 里的 QRunnable，工作线程内 setSocketDescriptor() 后自己跑事件循环，"
             "主线程通过信号槽把待发消息投递给工作对象。这套思路被采用，"
             "落地时把“事件循环”改成了 10 ms 轮询 + 发送队列，代码更短也更好调试。")
    add_body(body_cell,
             "运行验证：编译后依次登录 3 个客户端，服务器日志显示 3 条连接分别由线程池处理，"
             "广播、私聊、退出都正常，主界面在收发过程中没有卡顿。")
    add_body(body_cell,
             "发现的问题一：AI 的方案把套接字留在主线程、只把处理逻辑丢进线程池，"
             "主线程仍然会直接 socket->write()，属于跨线程访问同一对象，运行一段时间后偶发崩溃。"
             "自己的修改：让工作线程独占套接字，主线程只往加锁队列里放报文，"
             "彻底切断“主线程碰 socket”的路径（第四节的三条分工就是这么定下来的）。")
    add_body(body_cell,
             "发现的问题二：演示跑到“王五退出”这一步时程序卡死。日志停在“发送退出请求（quit）”之后，"
             "说明是收尾阶段出的问题。排查后发现 ClientWorker 既 setAutoDelete(true) 交给了 QThreadPool，"
             "又在 handleClosed() 里 deleteLater()，对象被释放两次，堆被破坏后主线程就卡在事件循环里。"
             "自己的修改：改为 setAutoDelete(false)，生命周期统一由 ChatServer 管理；"
             "改完后同样的退出流程连续跑 5 遍都稳定，日志与用户列表也都正确。")
    add_body(body_cell,
             "结论：AI 写的网络代码在“能连通”这一层通常没问题，但线程归属、对象生命周期这些隐形约定"
             "必须自己盯着。这次两个问题都不是靠读代码看出来的，而是靠“日志停在哪一行”“连跑多遍是否稳定”发现的，"
             "所以后面每一步我都保留了日志与验证记录。")

    # =====================================================================
    add_heading(body_cell, "十二、实验总结", 1)
    add_body(body_cell,
             "这次实验把网络编程和多线程真正连在一起用了一遍。最深的体会是：多线程带来的复杂度不在“开线程”，"
             "而在“谁拥有这个对象”。套接字归属工作线程以后，主线程再也不能顺手 write，"
             "所有发送都要经过队列；也正因为这条约束，广播才不需要加锁保护套接字，"
             "每个连接各写各的，一个慢客户端也不会拖住其他人。")
    add_body(body_cell,
             "第二个体会是协议边界要自己划。最初直接发 JSON 字符串，本地测试偶尔正常，"
             "连续快速发送时就开始出现“消息被截断”“两条消息粘在一起”的怪现象。"
             "加上 4 字节长度前缀之后问题消失，也顺手做了 1 MB 上限，防止畸形报文把内存吃光。")
    add_body(body_cell,
             "第三个体会是异常路径比正常路径更值得写。客户端崩溃不会发 quit，服务器只能靠读写出错发现；"
             "用户列表如果只在登录时刷新，退出后就会留下“幽灵用户”。"
             "这次的收尾逻辑统一放在 handleClosed() 里，正常退出与异常断开走同一条清理路径，"
             "再用 m_graceful 区分日志措辞，测试用例 T4、T5 就是专门盯这两条的。")
    add_body(body_cell,
             "不足之处也很清楚：目前没有心跳机制，网线被拔掉这类“半开连接”只能等系统 TCP 超时才能发现；"
             "私聊没有离线消息；消息也没有做持久化。后续可以加一个 30 秒的 ping/pong，"
             "把消息落到 SQLite（正好复用实验3的数据库），再把界面换成聊天气泡样式。"
             "本次实验的代码、截图与视频已全部提交到 GitHub，可直接复现。")

    document.save(OUTPUT)
    return OUTPUT, figures[0], tables[0]


def export_pdf(docx_path, pdf_path):
    """用 Word 把 docx 转成 PDF，顺便拿到页数。"""
    import win32com.client

    word = win32com.client.DispatchEx("Word.Application")
    word.Visible = False
    document = word.Documents.Open(docx_path, ReadOnly=True)
    try:
        document.SaveAs2(pdf_path, 17)
        pages = document.ComputeStatistics(2)
    finally:
        document.Close(0)
        word.Quit()
    return pages


def locate_blocks(pdf_path):
    """找出每个代码块第一行落在第几页、页内什么高度，判断它是否会被分页切开。"""
    import pymupdf

    document = pymupdf.open(pdf_path)
    found = {}
    tails = {}
    keys = list(BLOCK_INFO) + list(FIGURE_INFO)
    for number, page in enumerate(document):
        height = page.rect.height
        for block in page.get_text("dict")["blocks"]:
            for line in block.get("lines", []):
                text = "".join(span["text"] for span in line["spans"]).replace(" ", "")
                for key in keys:
                    if key in text and key not in found:
                        found[key] = (number, line["bbox"][1], height)
                    elif key in BLOCK_INFO and key in found:
                        tail = BLOCK_INFO[key][1]
                        if tail and tail in text:
                            tails[key] = number
    document.close()

    force_code = set()
    force_figure = set()
    for key, (_page, y, height) in found.items():
        if key in BLOCK_INFO:
            lines = BLOCK_INFO[key][0]
            # 首尾不在同一页 = 代码块被切开，整块挪到下一页
            if key in tails and tails[key] != _page:
                force_code.add(key)
            elif lines >= 10 and y > height * 0.74:
                force_code.add(key)
        else:
            # 图题跑到页首，说明图还留在上一页，整块图挪到这一页
            if y < height * 0.2:
                force_figure.add(key)
    return force_code, force_figure, found


def verify(path):
    document = Document(path)
    body_cell = document.tables[0].rows[4].cells[0]
    text = body_cell.text
    images = len(document.inline_shapes)
    print("输出：", path)
    print("段落数：", len(body_cell.paragraphs), " 表格数：", len(body_cell.tables), " 插图数：", images)
    for keyword in ["subdirs", "线程池", "JSON", "用户列表", "GitHub 日志", "测试结果",
                    "AI 辅助开发过程记录", "实验总结"]:
        print(f"  包含“{keyword}”：", keyword in text)


if __name__ == "__main__":
    prepared = prepare_images()
    pdf_path = os.path.join(LAB, "_preview.pdf")
    output = OUTPUT
    for attempt in range(1, 5):
        BLOCK_INFO.clear()
        FIGURE_INFO.clear()
        output, figure_count, table_count = build(prepared)
        pages = export_pdf(output, pdf_path)
        code_breaks, figure_breaks, found = locate_blocks(pdf_path)
        new_code = code_breaks - FORCE_BREAK
        new_figure = figure_breaks - FORCE_FIGURE_BREAK
        print(f"第 {attempt} 轮：{pages} 页，插图 {figure_count} 张，表格 {table_count} 张，"
              f"定位 {len(found)}/{len(BLOCK_INFO) + len(FIGURE_INFO)} 处，"
              f"新增代码分页 {len(new_code)} 处、图分页 {len(new_figure)} 处")
        if not new_code and not new_figure:
            break
        FORCE_BREAK.update(new_code)
        FORCE_FIGURE_BREAK.update(new_figure)
    verify(output)