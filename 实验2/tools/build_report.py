# -*- coding: utf-8 -*-
"""按实验报告模板生成《实验2-简单文本编辑器》完成稿。

思路：
  1. 以模板 docx 为基础，保留封面、表格与“实验目标/条件/内容”等部分；
  2. 把第 5 行单元格里“实验步骤及结果：”之后的内容整体替换为本次实验的真实内容；
  3. 截图统一裁边、缩放后插入，代码块用等宽字体 + 浅灰底纹；
  4. 生成后重新打开校验段落数、图片数与关键文字。
"""

import copy
import os
import re
import subprocess
import sys

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Inches, Pt, RGBColor
from PIL import Image

ROOT = r"D:\1-dgut\QT"
LAB = os.path.join(ROOT, "实验2")
TEMPLATE = os.path.join(LAB, "实验2-简单文本编辑器_2026秋.docx")
OUTPUT = os.path.join(LAB, "实验2-简单文本编辑器_2026秋-完成.docx")
SHOTS = os.path.join(LAB, "screenshots")
FIGDIR = os.path.join(LAB, "报告插图")

BODY_FONT = "宋体"
CODE_FONT = "Consolas"
BODY_SIZE = 12
CODE_SIZE = 9

# 调试用：只生成前 N 个一级小节（默认全部）
_section_count = 0
_section_limit = int(os.environ.get("REPORT_SECTION_LIMIT", "999"))


class StopBuild(Exception):
    pass

# ---------------------------------------------------------------------------
# 截图准备：裁掉窗口外的桌面边缘，并缩放到适合排版的像素宽度
# ---------------------------------------------------------------------------
def prepare_images():
    os.makedirs(FIGDIR, exist_ok=True)
    prepared = {}
    for name in sorted(os.listdir(SHOTS)):
        if not name.lower().endswith(".png"):
            continue
        src = os.path.join(SHOTS, name)
        image = Image.open(src).convert("RGB")
        width, height = image.size
        box = (20, 10, width - 20, height - 20)
        image = image.crop(box)
        target_width = 1600
        if image.width > target_width:
            ratio = target_width / image.width
            image = image.resize((target_width, int(image.height * ratio)), Image.LANCZOS)
        dst = os.path.join(FIGDIR, name)
        image.save(dst, "PNG", optimize=True)
        prepared[name] = dst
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


def _pPr_insert(ppr, element, successors):
    """按 OOXML 规定顺序把元素插入 pPr。"""
    ppr.insert_element_before(element, *successors)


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


def add_heading(cell, text, level=1):
    global _section_count
    if level == 1:
        _section_count += 1
        if _section_count > _section_limit:
            # 调试分支：保存已生成的部分文档后立即退出
            _current_document.save(os.environ["REPORT_PARTIAL_OUT"])
            print("partial saved, sections:", _section_count - 1)
            os._exit(0)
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
    paragraph = cell.add_paragraph()
    fmt = paragraph.paragraph_format
    fmt.alignment = WD_ALIGN_PARAGRAPH.LEFT
    fmt.line_spacing = 1.0
    fmt.space_before = Pt(4)
    fmt.space_after = Pt(8)
    fmt.left_indent = Cm(0.4)
    fmt.right_indent = Cm(0.2)
    fmt.keep_together = True
    fmt.widow_control = True

    ppr = paragraph._p.get_or_add_pPr()
    borders = OxmlElement("w:pBdr")
    for edge in ("top", "left", "bottom", "right"):
        element = OxmlElement(f"w:{edge}")
        element.set(qn("w:val"), "single")
        element.set(qn("w:sz"), "4")
        element.set(qn("w:space"), "3")
        element.set(qn("w:color"), "D8E0EA")
        borders.append(element)
    _pPr_insert(ppr, borders, _PPR_AFTER_PBDR)

    shading = OxmlElement("w:shd")
    shading.set(qn("w:val"), "clear")
    shading.set(qn("w:color"), "auto")
    shading.set(qn("w:fill"), "F6F8FA")
    _pPr_insert(ppr, shading, _PPR_AFTER_SHD)

    run = paragraph.add_run(code)
    _set_run_font(run, CODE_FONT, CODE_SIZE, color=RGBColor(0x1B, 0x27, 0x33), east_asia="宋体")
    return paragraph


def add_figure(cell, image_path, caption, width_in=6.5):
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


def add_table(cell, headers, rows, widths_in, caption=None, font_size=9.5):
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

    # add_table 会在表格后补一个空段落，压缩它，避免出现大片空白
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
def git_log_text():
    try:
        result = subprocess.run(
            ["git", "-C", ROOT, "log", "--oneline", "--decorate", "-n", "8", "--", "实验2"],
            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30,
        )
        if result.returncode == 0:
            return result.stdout.strip()
    except Exception as exc:  # noqa: BLE001
        print("git log 读取失败:", exc)
    return ""


def build(prepared):
    document = Document(TEMPLATE)

    # ---- 封面 ----
    title_paragraph = document.paragraphs[1]
    if title_paragraph.text.strip() == "实验报告模板":
        for run in title_paragraph.runs:
            run.text = ""
        title_paragraph.runs[0].text = "实验报告"

    # ---- 基本信息 ----
    table = document.tables[0]
    info = {
        (1, 1): "刘梓敬",
        (1, 3): "2024414290421",
        (1, 5): "软件四班",
        (2, 3): "2026-11-12",
    }
    for (row, col), value in info.items():
        cell = table.rows[row].cells[col]
        paragraph = cell.paragraphs[0]
        if not paragraph.runs:
            paragraph.add_run("")
        paragraph.runs[0].text = value
        _set_run_font(paragraph.runs[0], BODY_FONT, 10)

    # 去掉“实验目标”条目开头多余的“- ”，避免与模板自带的自动编号重复
    for paragraph in table.rows[4].cells[0].paragraphs:
        if paragraph.text.startswith("- "):
            for run in paragraph.runs:
                if run.text.startswith("- "):
                    run.text = run.text[2:]
                    break

    # ---- 实验条件：更新为实际使用的版本 ----
    body_cell = table.rows[4].cells[0]
    for paragraph in body_cell.paragraphs:
        if paragraph.text.startswith("软件条件"):
            for run in paragraph.runs[1:]:
                run.text = ""
            paragraph.runs[0].text = (
                "软件条件：Qt 6.7.2（MinGW 11.2.0 64 位）＋ Qt Creator 20.0.1，Git 2.55，"
                "Windows 11 25H2"
            )
        if paragraph.text.startswith("参考资料"):
            break

    # 在“参考资料”最后一条后补一行源码仓库说明
    from docx.text.paragraph import Paragraph

    url_paragraph = None
    for paragraph in body_cell.paragraphs:
        if paragraph.text.strip().startswith("https://doc.qt.io/qt-5/qtwidgets-widgets-codeeditor"):
            url_paragraph = paragraph
            break
    if url_paragraph is not None:
        new_element = OxmlElement("w:p")
        url_paragraph._p.addnext(new_element)
        repo_paragraph = Paragraph(new_element, url_paragraph._parent)
        repo_paragraph.style = url_paragraph.style
        repo_format = repo_paragraph.paragraph_format
        repo_format.line_spacing = 1.5
        repo_format.space_before = Pt(0)
        repo_format.space_after = Pt(0)
        repo_run = repo_paragraph.add_run(
            "源码仓库：https://github.com/zi-67/QtCourse （实验2/TextEditor 目录）")
        _set_run_font(repo_run, BODY_FONT, 12)

    # ---- 清空“实验步骤及结果”之后的占位内容 ----
    # 先删掉模板表格末尾的空行，否则正文很长时会多出一整页空白
    for extra_row in table.rows[5:]:
        extra_row._tr.getparent().remove(extra_row._tr)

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
    global _current_document
    _current_document = document

    def fig(shot, caption, width=6.5):
        figures[0] += 1
        add_figure(body_cell, prepared[shot], f"图 2-{figures[0]}  {caption}", width)

    def tbl(headers, rows, widths, caption):
        tables[0] += 1
        add_table(body_cell, headers, rows, widths, f"表 2-{tables[0]}  {caption}")

    # =====================================================================
    # 0. 工程概述
    # =====================================================================
    add_body(body_cell,
             "本实验在 Qt Creator 中新建 Qt Widgets Application 工程 texteditor.pro，完整源码位于源码仓库的 "
             "实验2/TextEditor 目录。工程按“界面与逻辑分离”的思路组织：mainwindow.ui 只描述界面结构；"
             "MainWindow 负责把 Action 与具体操作连接起来，并维护“文件路径—修改状态—窗口标题”三者的一致；"
             "CodeEditor 负责带行号栏的文本编辑；三个对话框各自只收集用户输入、发出信号，不直接操作编辑器。"
             "主程序与生成本报告截图的自动化程序通过 texteditor.pri 共用同一份源文件，因此截图中的每一次操作"
             "都走正式程序的代码路径，而不是另外编写一套演示代码。")

    tbl(["文件", "类型", "职责"],
        [["texteditor.pro / .pri", "qmake 工程", "声明 Qt 模块、源文件与主程序/截图程序共用的文件清单"],
         ["mainwindow.ui", "Designer 界面", "菜单栏、三个工具栏、状态栏与中央编辑器（含控件提升）"],
         ["mainwindow.h / .cpp", "主窗口", "Action 连接、文件读写、查找替换、状态栏与标题维护"],
         ["codeeditor.h / .cpp", "自定义控件", "从 QPlainTextEdit 派生，绘制与显隐行号栏"],
         ["finddialog.h / .cpp", "对话框", "查找条件的输入与查找结果提示"],
         ["replacedialog.h / .cpp", "对话框", "查找/替换条件的输入与替换结果提示"],
         ["aboutdialog.h / .cpp", "对话框", "程序名称、版本、开发者与运行环境"],
         ["res.qrc + icons/*.png", "资源", "20 个 32×32 自绘图标，供菜单与工具栏使用"],
         ["tools/shots/", "辅助工程", "自动截图与录屏驱动，只复用源码，不进入正式程序"]],
        [1.55, 1.15, 4.0],
        "工程文件组成")

    add_body(body_cell,
             "开发与运行环境为 Windows 11 25H2 + Qt 6.7.2（MinGW 11.2.0 64 位）+ Qt Creator 20.0.1。"
             "下面按模板给出的 12 个步骤依次说明设计思路、关键代码与运行结果；第 13 步补充选做的定时自动保存，"
             "第 14、15 步分别是 AI 辅助开发过程记录与边界/异常测试。为便于对照代码，文中代码片段均取自工程源码，"
             "省略号表示省略的无关语句。")

    # =====================================================================
    # 1. UI
    # =====================================================================
    add_heading(body_cell, "1. UI 界面布局与设计")

    add_body(body_cell,
             "主窗口 MainWindow 的界面在 Qt Designer 中完成，保存为 mainwindow.ui。窗口自上而下由四部分组成："
             "顶部是 QMenuBar，包含“文件、编辑、格式、视图、帮助”5 个菜单；其下依次是三个 QToolBar"
             "（文件工具栏、编辑工具栏、格式工具栏）；底部是 QStatusBar；中间是中央部件 centralwidget。"
             "中央部件本身是一个普通 QWidget，内部放一个 QVBoxLayout（objectName 为 verticalLayout），"
             "布局中只有一个编辑控件 editor。")

    add_body(body_cell,
             "中央布局的 layoutMargins 设为左、上、右、下各 4px，spacing 设为 0。这两项参数的作用是："
             "4px 边距让编辑区的文字与工具栏、状态栏之间保留一点呼吸空间，不会紧贴边框；spacing = 0 则避免在"
             "只有一个子控件时再额外产生间距。编辑控件在 Designer 中先按普通 QPlainTextEdit 摆放并设置属性，"
             "再通过“提升（promote）”替换为自定义的 CodeEditor 类（第 12 步详述），这样界面设计阶段仍然可以"
             "使用 Designer 的属性编辑器和预览功能，运行期得到的却是带行号栏的派生类。")

    add_body(body_cell,
             "所有动作都在 Action 编辑器中创建，并按功能分组成 5 个菜单与 3 个工具栏，见表 2-2。菜单和工具栏"
             "共享同一批 QAction：同一个 actionSave 既出现在“文件”菜单，也出现在文件工具栏，因此图标、快捷键、"
             "使能状态只需要维护一份，天然保持一致。分隔线用“分隔符”把同一菜单内的动作分成若干组，例如“文件”菜单"
             "被分为“新建/打开”“保存/另存为”“退出”三组。")

    tbl(["分组", "菜单", "工具栏", "包含的动作（快捷键）"],
        [["文件", "文件(F)", "文件工具栏", "新建 Ctrl+N、打开 Ctrl+O、保存 Ctrl+S、另存为 Ctrl+Shift+S、退出 Ctrl+Q"],
         ["编辑", "编辑(E)", "编辑工具栏", "撤销 Ctrl+Z、重做 Ctrl+Y、剪切 Ctrl+X、复制 Ctrl+C、粘贴 Ctrl+V、"
                                          "全选 Ctrl+A、查找 Ctrl+F、替换 Ctrl+H"],
         ["格式", "格式(O)", "格式工具栏", "字体、字体颜色、背景颜色、自动换行、显示行号"],
         ["视图", "视图(V)", "—", "工具栏、状态栏、定时自动保存"],
         ["帮助", "帮助(H)", "—", "关于、关于 Qt"]],
        [0.7, 0.85, 1.05, 4.1],
        "菜单与工具栏的功能分组")

    add_body(body_cell,
             "工具栏按钮采用 ToolButtonTextUnderIcon（图标在上、文字在下）样式，图标 24×24。16 个工具按钮若都使用"
             "完整文字，在 1180px 宽的窗口中会被挤进溢出菜单，因此每个 Action 另设 2 个字的 iconText（如“另存”"
             "“颜色”“换行”“行号”），菜单中仍显示完整名称（如“另存为(A)…”）。这样既保留了图标的可读性，"
             "又保证三个工具栏在一行内完整显示。")

    add_code(body_cell, """<!-- mainwindow.ui：中央部件采用垂直布局，并设置 layoutMargins -->
<widget class="QWidget" name="centralwidget">
 <layout class="QVBoxLayout" name="verticalLayout">
  <property name="spacing"><number>0</number></property>
  <property name="leftMargin"><number>4</number></property>
  <property name="topMargin"><number>4</number></property>
  <property name="rightMargin"><number>4</number></property>
  <property name="bottomMargin"><number>4</number></property>
  <item>
   <widget class="CodeEditor" name="editor"/>   <!-- 由 QPlainTextEdit 提升而来 -->
  </item>
 </layout>
</widget>

<!-- 提升信息由 Designer 的“提升为...”对话框生成 -->
<customwidgets>
 <customwidget>
  <class>CodeEditor</class>
  <extends>QPlainTextEdit</extends>
  <header>codeeditor.h</header>
 </customwidget>
</customwidgets>""")

    fig("01_main_window.png", "主界面：菜单栏、文件/编辑/格式三个工具栏、行号与状态栏")

    add_body(body_cell,
             "图 2-1 中标题栏显示“样例文本.txt - 简易文本编辑器”，没有 * 号，说明文件刚打开且未修改；"
             "状态栏右侧依次是光标位置、字符数、修改状态与自动保存状态。图 2-2 是展开的“文件”菜单，"
             "可以清楚看到分隔线把 5 个动作分成三组，动作右侧显示的是 Action 编辑器中设置的快捷键。")

    fig("02_menu_file.png", "“文件”菜单：分隔线按功能分组，右侧显示快捷键")

    # =====================================================================
    # 2. 关于对话框
    # =====================================================================
    add_heading(body_cell, "2. 关于对话框")

    add_body(body_cell,
             "“关于”对话框采用“代码 + 布局管理器”实现，与主窗口的 Designer 方式配合，正是本实验要求的混合式 UI 设计。"
             "窗口固定宽度 520px，左侧是 72×72 的程序图标，右侧自上而下依次是标题、版本号、功能说明、信息网格"
             "（作者、学号、班级、运行环境、构建时间）和底部按钮行；图标与右侧内容用 QHBoxLayout 并排，"
             "按钮行用 addStretch() 把“关于 Qt”推到左边、“确定”推到右边。")

    add_body(body_cell,
             "信息网格中的“运行环境”一行直接取 QT_VERSION_STR 与 QSysInfo::prettyProductName()，"
             "“构建时间”使用编译器内置的 __DATE__ 与 __TIME__。这样对话框显示的信息与本次编译的实际情况一致，"
             "不需要手工维护，也不会出现“版本号与程序不符”的情况。“关于 Qt”按钮连接到 QApplication::aboutQt，"
             "可以查看 Qt 自身的版本与许可信息。")

    add_code(body_cell, """// aboutdialog.cpp：信息网格与按钮连接
addInfo(0, tr("作者："), tr("刘梓敬"));
addInfo(1, tr("学号："), tr("2024414290421"));
addInfo(2, tr("班级："), tr("软件四班"));
addInfo(3, tr("运行环境："), tr("Qt %1 · %2").arg(QT_VERSION_STR, QSysInfo::prettyProductName()));
addInfo(4, tr("构建时间："), QStringLiteral(__DATE__ " " __TIME__));

connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);
connect(btnAboutQt, &QPushButton::clicked, qApp, &QApplication::aboutQt);""")

    fig("05_about_dialog.png", "“关于”对话框：图标、版本、开发者信息与运行环境")

    # =====================================================================
    # 3. 查找对话框
    # =====================================================================
    add_heading(body_cell, "3. 查找对话框")

    add_body(body_cell,
             "查找对话框是非模态的 QDialog，打开后仍可以继续编辑文本，符合文本编辑器的使用习惯。对话框只做两件事："
             "收集查找条件（关键字、区分大小写、全字匹配、向上查找），并在下方状态行显示查找结果；真正的查找动作由"
             "MainWindow 完成。这样“查找逻辑”在程序中只有一份，查找与替换两个对话框不会各自实现一遍，"
             "也不会出现两处行为不一致。")

    add_body(body_cell,
             "对话框通过 findNextRequested() 信号请求查找，MainWindow 查完后调用 setStatusText() 回填结果："
             "找到时状态行显示绿色文字（如“已定位到第 8 行”），未找到时显示红色文字。输入框设置了"
             "setClearButtonEnabled(true)，输入框回车与“查找下一个”按钮发出同一个信号；修改关键字时会自动清除"
             "上一次的结果提示，避免用户误以为新关键字也已经找到。")

    add_code(body_cell, """// finddialog.cpp：条件控件与状态行
m_checkCase = new QCheckBox(tr("区分大小写(&C)"), this);
m_checkWholeWord = new QCheckBox(tr("全字匹配(&W)"), this);
m_checkBackward = new QCheckBox(tr("向上查找(&U)"), this);
m_labelStatus = new QLabel(tr("输入要查找的文本，按 Enter 键开始查找"), this);
m_labelStatus->setWordWrap(true);
m_labelStatus->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

// 回车与按钮发出同一个请求信号，真正的查找交给 MainWindow
connect(m_lineEdit, &QLineEdit::returnPressed, this, &FindDialog::findNextRequested);
connect(m_btnFind, &QPushButton::clicked, this, &FindDialog::findNextRequested);""")

    fig("06_find_dialog.png", "查找对话框：定位到第 8 行，文本中对应的匹配项被选中")

    # =====================================================================
    # 4. 替换对话框
    # =====================================================================
    add_heading(body_cell, "4. 替换对话框")

    add_body(body_cell,
             "替换对话框在查找对话框的基础上增加“替换为”输入框，并把按钮扩充为四个：查找下一个、替换、全部替换、"
             "关闭。四个按钮分别发出 findNextRequested()、replaceRequested()、replaceAllRequested() 三个信号"
             "（关闭直接调用 QDialog::close），按钮顺序按“定位—单个替换—批量替换—关闭”排列，符合从单个到批量的"
             "操作习惯。")

    add_body(body_cell,
             "与查找对话框一样，替换对话框也不直接操作编辑器：它只负责把两个输入框的内容与两个选项传递给 MainWindow。"
             "这样替换的语义（是否需要选中匹配项才替换、全部替换是否可以一次撤销）都集中在主窗口一处实现，"
             "对话框本身保持“薄”。")

    add_code(body_cell, """// replacedialog.cpp：三个动作分别对应三个信号
connect(btnFind, &QPushButton::clicked, this, &ReplaceDialog::findNextRequested);
connect(btnReplace, &QPushButton::clicked, this, &ReplaceDialog::replaceRequested);
connect(btnReplaceAll, &QPushButton::clicked, this, &ReplaceDialog::replaceAllRequested);
connect(btnClose, &QPushButton::clicked, this, &QDialog::close);

// 查找条件变化时清除旧提示
connect(m_editFind, &QLineEdit::textEdited, this, [this] {
    m_labelStatus->setStyleSheet(QStringLiteral("color: #555555;"));
    m_labelStatus->setText(tr("先“查找下一个”定位，再“替换”当前匹配项，或直接“全部替换”"));
});""")

    fig("08_replace_one.png", "替换单个匹配项：替换 1 处并提示后面没有更多匹配项")

    # =====================================================================
    # 5. 文件操作
    # =====================================================================
    add_heading(body_cell, "5. 新建、打开、保存、另存为")

    add_body(body_cell,
             "文件操作的核心是维护“文件路径 + 修改状态 + 窗口标题”三者的同步。m_filePath 为空表示尚未保存过的新文件；"
             "修改状态直接使用 QTextDocument::isModified()，在 setPlainText() 与保存成功后显式置为 false；"
             "窗口标题使用 Qt 的占位符写法“%1[*] - 简易文本编辑器”，再配合 setWindowModified()，"
             "Windows 会在标题中自动加上 * 号。因此修改、撤销回未修改状态、保存、另存为这几种操作都会立即反映到标题上。")

    add_code(body_cell, """// mainwindow.cpp：标题联动
void MainWindow::updateWindowTitle()
{
    setWindowModified(m_editor->document()->isModified());
    setWindowTitle(tr("%1[*] - 简易文本编辑器").arg(displayFileName()));
}""")

    add_body(body_cell,
             "新建：先调用 maybeSave() 询问是否保存未保存的修改，再 clear() 编辑器并清空文件路径，标题回到“未命名”。"
             "打开：统一走 openFile(path)，依次判断“文件不存在 / 路径是文件夹 / 没有读取权限 / QFile 打开失败”，"
             "并对内容做两步额外处理——检测 NUL 字节（多半是二进制文件，先向用户确认），以及按“UTF-8 BOM → UTF-16 BOM → "
             "严格 UTF-8 → 系统本地编码（GBK）”的顺序解码，避免打开别人保存的 GBK 文本时出现乱码。")

    add_code(body_cell, """// mainwindow.cpp：打开文件时的异常处理与解码
const QFileInfo info(path);
if (!info.exists()) {                       // ① 文件不存在
    showMessageBox(this, QMessageBox::Critical, tr("打开失败"),
                   tr("文件不存在：\\n%1\\n\\n请检查文件名或路径是否正确。")
                       .arg(QDir::toNativeSeparators(path)), {tr("确定")});
    return false;
}
if (info.isDir()) { /* ② 目标是文件夹 */ }
if (!info.isReadable()) { /* ③ 没有读取权限 */ }

QFile file(path);
if (!file.open(QIODevice::ReadOnly)) { /* ④ 打开失败，显示 errorString() */ }

const QByteArray raw = file.readAll();
if (raw.contains('\\0')) {                  // ⑤ 含 NUL 字节：疑似二进制文件，先确认
    if (showMessageBox(this, QMessageBox::Warning, tr("文件格式提示"), /* ... */,
                       {tr("继续打开"), tr("取消")}, 1) != 0)
        return false;
}
m_editor->setPlainText(decodeFileContent(raw));   // BOM / UTF-8 / GBK 自动识别""")

    add_body(body_cell,
             "保存与另存为的区别体现在 saveFile() 中：没有路径时转调 saveFileAs()，所以对新建文件直接按 Ctrl+S 也能"
             "正常保存；saveFileTo() 写入成功后同时更新 m_filePath 与标题，这就是“另存为”之后标题变成新文件名的原因。"
             "写入失败（目录不存在、没有写权限）时给出具体原因并保持原路径不变，文档仍然是“未保存”状态，"
             "不会出现“以为存上了其实没写进去”的情况。")

    add_code(body_cell, """bool MainWindow::saveFile()
{
    if (m_filePath.isEmpty())
        return saveFileAs();            // 新文件：Ctrl+S 等价于“另存为”
    return saveFileTo(m_filePath);
}

bool MainWindow::saveFileTo(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        showMessageBox(this, QMessageBox::Critical, tr("保存失败"), /* 提示原因 */);
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);   // 统一 UTF-8 保存，避免跨平台乱码
    out << m_editor->toPlainText();
    out.flush();

    m_filePath = path;                        // 另存为后路径随之更新
    m_editor->document()->setModified(false);
    updateWindowTitle();
    return true;
}""")

    add_body(body_cell,
             "关闭窗口时由 closeEvent() 拦截：若文档已修改，则弹出“保存 / 不保存 / 取消”三个按钮，分别对应"
             "“保存后退出 / 直接退出 / 取消退出”。选择“取消”时 event->ignore()，窗口保持打开，这就是图 2-18 的测试场景。")

    add_code(body_cell, """void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();     // 用户选择“取消”，窗口保持打开
}""")

    fig("20_save_as_title.png", "另存为“实验二-输出.txt”后，标题与状态栏同步更新为已保存")

    fig("21_new_file.png", "新建空白文档：标题回到“未命名”，字符数归零，状态栏显示“✓ 已保存”")

    # =====================================================================
    # 6. 撤销、重做、剪切、复制、粘贴、全选
    # =====================================================================
    add_heading(body_cell, "6. 撤销、重做、剪切、复制、粘贴、全选")

    add_body(body_cell,
             "这 6 个动作没有重新实现编辑逻辑，而是直接连接到 QPlainTextEdit 的内置槽函数 undo()、redo()、cut()、"
             "copy()、paste()、selectAll()。QPlainTextEdit 内部使用 QTextDocument 的命令栈，连接内置槽函数即可获得"
             "完整的撤销/重做语义（包括中文输入法的组合文本，未上屏的内容不会进入撤销栈）。这样既减少了代码量，"
             "也避免了自行实现时容易出现的“撤销粒度不对”“选中状态丢失”等问题。")

    add_body(body_cell,
             "动作的可用状态由控件信号驱动：undoAvailable(bool) 与 redoAvailable(bool) 直接连接到对应 QAction 的 "
             "setEnabled()；copyAvailable(bool) 触发 updateEditActions()，统一刷新剪切、复制、粘贴、全选的可用状态。"
             "因此刚打开文件时“撤销”是灰的，输入文字后变亮，撤销到底后“撤销”又变灰，而“重做”随之变亮——"
             "这些状态都不需要在业务代码里手工维护。")

    add_code(body_cell, """connect(ui->actionUndo, &QAction::triggered, m_editor, &QPlainTextEdit::undo);
connect(ui->actionRedo, &QAction::triggered, m_editor, &QPlainTextEdit::redo);
connect(ui->actionCut, &QAction::triggered, m_editor, &QPlainTextEdit::cut);
connect(ui->actionCopy, &QAction::triggered, m_editor, &QPlainTextEdit::copy);
connect(ui->actionPaste, &QAction::triggered, m_editor, &QPlainTextEdit::paste);
connect(ui->actionSelectAll, &QAction::triggered, m_editor, &QPlainTextEdit::selectAll);

// 使能状态由控件信号驱动
connect(m_editor, &QPlainTextEdit::undoAvailable, ui->actionUndo, &QAction::setEnabled);
connect(m_editor, &QPlainTextEdit::redoAvailable, ui->actionRedo, &QAction::setEnabled);
connect(m_editor, &QPlainTextEdit::copyAvailable, this, &MainWindow::updateEditActions);""")

    fig("10_undo_redo.png", "连续两次撤销后“撤销/重做”同时可用，撤销的是替换操作")

    # =====================================================================
    # 7. 字体、颜色、背景、自动换行
    # =====================================================================
    add_heading(body_cell, "7. 字体、字体颜色、背景色与自动换行")

    add_body(body_cell,
             "字体：QFontDialog::getFont() 返回用户选择的字体，applyEditorFont() 统一设置字体并同步 Tab 宽度"
             "（按当前字体下 4 个空格的宽度计算），保证设置字体后按 Tab 的缩进量仍然是 4 个字符宽。")

    add_body(body_cell,
             "字体颜色与背景色：QColorDialog::getColor() 取色后写入编辑器 QPalette 的 Text 与 Base 角色。"
             "使用调色板而不是给全文添加字符格式有两个好处：一是改色作用于整篇文档（包括之后输入的文字），"
             "二是不会产生大量撤销记录。行号栏在绘制时读取 Base 色并自动加深或提亮，所以把背景改成米色、"
             "深色之后行号依然可读（图 2-9 即为米色背景）。")

    add_body(body_cell,
             "自动换行：actionWordWrap 是可勾选动作，槽函数在 setLineWrapMode(WidgetWidth) 与 NoWrap 之间切换。"
             "打开时超长行在视口内折行、不出现水平滚动条；关闭时恢复单行并在需要时出现水平滚动条（图 2-10 与图 2-1 对比）。")

    add_code(body_cell, """void MainWindow::applyTextColor(const QColor &color)
{
    QPalette palette = m_editor->palette();
    palette.setColor(QPalette::Text, color);          // 正文颜色
    palette.setColor(QPalette::WindowText, color);
    m_editor->setPalette(palette);
}

void MainWindow::applyBackgroundColor(const QColor &color)
{
    QPalette palette = m_editor->palette();
    palette.setColor(QPalette::Base, color);          // 编辑区背景
    m_editor->setPalette(palette);
}

void MainWindow::toggleWordWrap(bool enabled)
{
    m_editor->setLineWrapMode(enabled ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
}""")

    fig("11_font_and_color.png", "字体改为 Consolas 13 磅，正文设为深色、背景设为米色")

    fig("12_word_wrap.png", "打开自动换行：第 21 行的长文本在视口右边界折行显示")

    # =====================================================================
    # 8. 工具栏、状态栏
    # =====================================================================
    add_heading(body_cell, "8. 工具栏与状态栏的显示/隐藏，状态栏信息更新")

    add_body(body_cell,
             "视图菜单中的“工具栏”和“状态栏”是两个可勾选动作，默认都处于勾选状态。工具栏的槽函数遍历"
             "findChildren<QToolBar*>() 并统一设置可见性，因此三个工具栏作为一个整体显示或隐藏；状态栏则直接"
             "连接到 QStatusBar::setVisible()。隐藏工具栏后，编辑区向上扩展约 90px，适合专注写作或演示（图 2-11）。")

    add_body(body_cell,
             "状态栏左侧是 showMessage() 的一次性提示（如“已保存到 …”“查找：未找到…”“已隐藏工具栏”），"
             "3～6 秒后自动消失；右侧用 addPermanentWidget() 常驻四个信息块：光标位置（行/列）、字符数、修改状态"
             "（● 未保存 / ✓ 已保存，用红绿两色区分）、自动保存状态。位置与字符数随 cursorPositionChanged、"
             "textChanged 信号实时刷新，修改状态随 QTextDocument::modificationChanged 刷新。")

    add_code(body_cell, """void MainWindow::updateStatusBar()
{
    const QPair<int, int> position = m_editor->cursorLineColumn();      // 1 基的行、列
    m_labelPosition->setText(tr("行 %1，列 %2").arg(position.first).arg(position.second));
    m_labelChars->setText(tr("字符数 %1").arg(m_editor->toPlainText().size()));

    const bool modified = m_editor->document()->isModified();
    m_labelModified->setText(modified ? tr("● 未保存") : tr("✓ 已保存"));
    m_labelModified->setStyleSheet(modified ? "padding: 0 8px; color: #c0392b;"
                                            : "padding: 0 8px; color: #1a7f37;");
    updateAutoSaveState();
}

void MainWindow::toggleToolBars(bool visible)
{
    for (QToolBar *toolBar : findChildren<QToolBar *>())
        toolBar->setVisible(visible);
    statusBar()->showMessage(visible ? tr("已显示工具栏") : tr("已隐藏工具栏"), 3000);
}""")

    fig("14_toolbar_hidden.png", "隐藏工具栏：编辑区向上扩展，状态栏仍显示位置与修改状态")

    # =====================================================================
    # 9. cut/copy/paste 使能
    # =====================================================================
    add_heading(body_cell, "9. 剪切、复制、粘贴按钮的使能问题")

    add_body(body_cell,
             "这三个动作的可用条件互不相同：剪切与复制要求编辑器中有选中文本；粘贴要求剪贴板里有可粘贴的内容，"
             "而剪贴板内容可能来自本程序，也可能来自浏览器、记事本等其它程序。如果只在初始化时计算一次，"
             "就会出现“选中了文字但复制按钮还是灰的”或者“剪贴板已有内容但粘贴不可用”的问题。")

    add_body(body_cell,
             "解决办法是把三者集中在 updateEditActions() 中计算：选中状态取 textCursor().hasSelection()，"
             "粘贴用控件自身的 canPaste()（它会判断剪贴板数据能否粘贴为纯文本），全选在文档为空时禁用。"
             "该函数由 copyAvailable、textChanged 以及剪贴板 dataChanged 三个信号触发，因此选中、输入文字、"
             "在别的程序里复制内容之后，按钮状态都会立即刷新。")

    add_code(body_cell, """void MainWindow::updateEditActions()
{
    const bool hasSelection = m_editor->textCursor().hasSelection();
    ui->actionCut->setEnabled(hasSelection);          // 剪切：要求有选中文本
    ui->actionCopy->setEnabled(hasSelection);         // 复制：要求有选中文本
    ui->actionPaste->setEnabled(m_editor->canPaste());// 粘贴：看剪贴板是否可粘贴
    ui->actionSelectAll->setEnabled(!m_editor->document()->isEmpty());
}

connect(QApplication::clipboard(), &QClipboard::dataChanged,
        this, &MainWindow::updateEditActions);        // 剪贴板变化后刷新""")

    fig("03_menu_edit_disabled.png", "光标在文档开头且未选中文本：“剪切/复制”为灰色，撤销可用")

    # =====================================================================
    # 10. 查找操作
    # =====================================================================
    add_heading(body_cell, "10. 查找窗口的操作逻辑")

    add_body(body_cell,
             "findTextFrom() 是查找的唯一入口，查找与替换两个对话框共用。实现上有三个关键点："
             "（1）起点：如果当前有选中文本，向下查找从选区末尾开始（from = selectionEnd()），向上查找从选区开头开始，"
             "否则会重复命中同一处，用户会觉得“查找没有前进”；"
             "（2）循环：一次查不到时回到文件开头（向上查找则回到文件末尾）再查一次，并在提示中说明“已从文件开头继续查找”，"
             "这样连续查找不会卡在末尾；"
             "（3）未找到：两个对话框同时显示红色提示，状态栏同步显示“查找：未找到…”。")

    add_code(body_cell, """void MainWindow::findTextFrom(QWidget *origin)
{
    QTextDocument::FindFlags flags;
    if (caseSensitive) flags |= QTextDocument::FindCaseSensitively;
    if (wholeWord)     flags |= QTextDocument::FindWholeWords;
    if (backward)      flags |= QTextDocument::FindBackward;

    QTextDocument *document = m_editor->document();
    const QTextCursor cursor = m_editor->textCursor();
    const int from = backward ? cursor.selectionStart() : cursor.selectionEnd();

    QTextCursor found = document->find(text, from, flags);
    bool wrapped = false;
    if (found.isNull()) {                      // 到末尾（或开头）后自动回绕
        const int edge = backward ? document->characterCount() - 1 : 0;
        found = document->find(text, edge, flags);
        wrapped = !found.isNull();
    }
    if (found.isNull()) {
        setStatus(tr("未找到“%1”").arg(text), false);
        return;
    }

    m_editor->setTextCursor(found);
    m_editor->ensureCursorVisible();
    QString message = tr("已定位到第 %1 行").arg(found.blockNumber() + 1);
    if (wrapped)
        message += backward ? tr("（已从文件末尾继续查找）") : tr("（已从文件开头继续查找）");
    setStatus(message, true);
}""")

    fig("07_find_not_found.png", "查找不存在的字符串：对话框红字提示“未找到”，状态栏同步提示")

    # =====================================================================
    # 11. 替换操作
    # =====================================================================
    add_heading(body_cell, "11. 替换窗口的操作逻辑")

    add_body(body_cell,
             "replaceOne() 只在“当前选中内容确实等于查找内容”时才执行替换，避免用户改过查找词之后误替换；"
             "替换成功后立即继续定位下一个匹配项，并在没有更多匹配项时明确提示“已替换 1 处，后面没有更多匹配项”，"
             "而不是笼统地说“未找到”。")

    add_body(body_cell,
             "replaceAll() 从头开始循环查找并插入替换文本。整段替换用 beginEditBlock() / endEditBlock() 包起来，"
             "因此一次 Ctrl+Z 就能撤销全部替换，而不是撤销几十次；替换完成后提示替换处数，未找到时提示“没有做任何替换”。"
             "正是由于这些编辑都通过 QTextCursor 完成，撤销/重做的行为与手工输入完全一致。")

    add_code(body_cell, """void MainWindow::replaceAll()
{
    QTextDocument::FindFlags flags;
    if (dialog->caseSensitive()) flags |= QTextDocument::FindCaseSensitively;
    if (dialog->wholeWord())     flags |= QTextDocument::FindWholeWords;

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
        return;
    }
    dialog->setStatusText(tr("已完成全部替换，共替换 %1 处").arg(count), true);
}""")

    fig("09_replace_all.png", "全部替换：3 处 QPlainTextEdit 被替换为 QTextEdit，状态栏与对话框同时提示处数")

    # =====================================================================
    # 12. 行号
    # =====================================================================
    add_heading(body_cell, "12. 从 QPlainTextEdit 派生带行号的 CodeEditor（promote）")

    add_body(body_cell,
             "行号显示参考参考资料 3 的 Code Editor 示例实现。CodeEditor 继承 QPlainTextEdit，内部多了一个"
             "LineNumberArea（普通 QWidget）子控件，放在视口左侧。行号栏宽度按最大行号的位数计算："
             "lineNumberAreaWidth() = 12 + 单个数字宽度 × 位数，再用 setViewportMargins() 把文本区右移相同的宽度，"
             "因此文本不会被行号覆盖，行数从 9 行增长到 10 行时行号栏会自动变宽。")

    add_body(body_cell,
             "行号在 lineNumberAreaPaintEvent() 中绘制：从 firstVisibleBlock() 开始，逐块累加 blockBoundingRect() "
             "的高度，只绘制与重绘区域相交的可见行，因此滚动时的开销与可见行数成正比而不是与文档总行数成正比。"
             "行号栏底色取 palette 的 Base 色并加深 4%，文字颜色取 Text 色并降低不透明度，所以换米色、深色背景时"
             "行号自动协调，不需要额外配置。")

    add_body(body_cell,
             "为了能把 CodeEditor 放进 Designer 设计的界面，使用了“提升”而不是手工 new：在 Designer 中右键编辑器 →"
             "“提升为…”，类名填 CodeEditor、头文件填 codeeditor.h，保存后 mainwindow.ui 中会生成图 2-1 代码块中的 "
             "<customwidget> 节点。uic 生成的 ui_mainwindow.h 里 editor 的类型就是 CodeEditor*，"
             "MainWindow 中可以直接调用 setLineNumbersVisible() 等自定义接口，不需要强制类型转换。")

    add_code(body_cell, """// codeeditor.cpp：行号栏宽度、视口边距与绘制
int CodeEditor::lineNumberAreaWidth() const
{
    int digits = 1;
    int maxBlockCount = qMax(1, blockCount());
    while (maxBlockCount >= 10) { maxBlockCount /= 10; ++digits; }
    return 12 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::updateLineNumberAreaWidth()
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);   // 文本区右移，让出行号栏
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    QColor background = palette().color(QPalette::Base);
    background = background.lightness() < 128 ? background.lighter(115) : background.darker(104);
    painter.fillRect(event->rect(), background);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            painter.drawText(0, top, m_lineNumberArea->width() - 6, fontMetrics().height(),
                             Qt::AlignRight | Qt::AlignVCenter, QString::number(blockNumber + 1));
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}""")

    add_body(body_cell,
             "显示/隐藏行号由“格式 → 显示行号”控制：隐藏时行号栏隐藏并把视口边距重新设为 0，文本区占满整个宽度；"
             "显示时重新计算宽度。图 2-15 与图 2-16 是同一段文本在两种状态下的对比。")

    fig("13b_line_numbers_on.png", "显示行号：行号栏宽度随行号位数自动调整，底色比编辑区略深")

    fig("13_line_numbers_off.png", "关闭行号：视口边距归零，文本区占满整个视口宽度")

    # =====================================================================
    # 13. 自动保存
    # =====================================================================
    add_heading(body_cell, "13. 定时自动保存（选做）")

    add_body(body_cell,
             "视图菜单中提供“定时自动保存”可勾选项。勾选后启动一个 30 秒的 QTimer；每次超时若文档已修改且已有保存路径，"
             "就把内容静默写回原文件，并在状态栏提示“已在 HH:mm:ss 自动保存”；如果文档从未保存过（没有路径），"
             "则跳过本次并提示先手动保存一次——这样既不会把内容写进临时目录导致用户找不到文件，也不会在用户没注意时"
             "把文件写到意料之外的位置。状态栏右侧常驻显示当前状态“自动保存：30 秒”或“自动保存：关”。")

    add_code(body_cell, """void MainWindow::toggleAutoSave(bool enabled)
{
    if (enabled) {
        m_autoSaveTimer->start();
        statusBar()->showMessage(tr("已开启定时自动保存：每 %1 秒一次").arg(kAutoSaveIntervalMs / 1000), 4000);
    } else {
        m_autoSaveTimer->stop();
        statusBar()->showMessage(tr("已关闭定时自动保存"), 4000);
    }
    updateAutoSaveState();
}

void MainWindow::autoSave()
{
    if (!m_editor->document()->isModified())
        return;                                   // 没有修改，不必写盘
    if (m_filePath.isEmpty()) {
        statusBar()->showMessage(tr("自动保存跳过：文件尚未指定保存位置，请先手动保存一次"), 6000);
        return;
    }
    if (saveFileTo(m_filePath))
        statusBar()->showMessage(tr("已在 %1 自动保存")
            .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))), 5000);
}""")

    fig("19_auto_save.png", "开启定时自动保存：状态栏右侧显示“自动保存：30 秒”")

    # =====================================================================
    # 14. AI 辅助开发过程
    # =====================================================================
    add_heading(body_cell, "14. AI 辅助开发过程记录")

    add_body(body_cell,
             "本实验的代码编写、错误排查与界面调整都使用了 AI 编程助手（DeepSeek / Claude 类对话式工具）。"
             "AI 在生成界面骨架、Action 连接、行号栏绘制、QColorDialog/QFontDialog 的调用方式等方面节省了大量时间，"
             "但也出现了若干“看起来合理、运行起来不对”的结果，必须通过运行、调试与测试逐一验证。下面记录一个最有"
             "代表性的过程。")

    add_heading(body_cell, "（1）问题", level=2)
    add_body(body_cell,
             "查找功能的“连续查找”在文件末尾会卡住：光标停在最后一处匹配项上时再次点击“查找下一个”，界面没有任何反应，"
             "既没有跳到下一处，也没有提示未找到，用户容易以为程序卡死。")

    add_heading(body_cell, "（2）提示词（节选）", level=2)
    add_body(body_cell,
             "“我在 QPlainTextEdit 中实现查找，用 document()->find(text, m_editor->textCursor(), flags) 从当前光标"
             "继续查找。但当光标停在最后一处匹配上时再点“查找下一个”没有反应，也不提示未找到。请给出能连续查找、"
             "到末尾自动回到开头的实现，并说明 QTextDocument::find 的 from 参数在有选区时究竟从哪个位置开始查找。”"
             "（提示词中附上了 30 行相关代码和用户操作步骤）")

    add_heading(body_cell, "（3）AI 给出的方案", level=2)
    add_code(body_cell, """// AI 首次生成的写法（存在问题，已废弃）
QTextCursor found = m_editor->document()->find(text, m_editor->textCursor(), flags);
if (found.isNull())
    found = m_editor->document()->find(text, 0, flags);   // 回绕""")
    add_body(body_cell,
             "AI 的解释是：有选区时 find() 会从选区起点开始查找，所以传入当前光标即可自动前进。方案看起来简洁，"
             "并且确实包含了“回到开头”的回绕分支。")

    add_heading(body_cell, "（4）运行验证", level=2)
    add_body(body_cell,
             "用“QPlainTextEdit”作为关键字，在样例文本上连续点击“查找下一个”：第一次定位到第 8 行；第二次选区仍停在第 8 行"
             "（光标在选区起点）；第三次依旧不动。把光标手工拖到最后一行再点击，才跳到第 8 行。说明 AI 的解释不成立——"
             "实际是从光标所在位置开始查找，而定位后光标恰好停在选区开头，于是每次都重新命中同一处，表现为“查找没有前进”。")

    add_heading(body_cell, "（5）发现的问题", level=2)
    add_body(body_cell,
             "① 起点错误：没有跳过当前选区，导致重复命中；② 回绕分支没有区分查找方向，向上查找时回绕到文件开头是错的；"
             "③ 查不到时没有任何提示；④ 回绕之后用户不知道已经回到开头，容易误以为找到了新的位置。")

    add_heading(body_cell, "（6）自己的修改", level=2)
    add_body(body_cell,
             "改用带整数下标的 find(text, from, flags)，显式按方向计算起点：向下查找 from = selectionEnd()，"
             "向上查找 from = selectionStart()，从而跳过当前选区；查不到时按方向回绕（向下从头、向上从末尾），"
             "并用 wrapped 标志在提示中说明；最后在两个对话框的状态行与状态栏同时给出“已定位到第 N 行"
             "（已从文件开头继续查找）”或“未找到”。完整实现见第 10 步的 findTextFrom()。")

    add_body(body_cell,
             "修改后再次验证：连续点击 4 次依次定位到第 8、11、26 行，第 4 次回到第 8 行并提示“（已从文件开头继续查找）”；"
             "把关键字改成不存在的“QWidgetStack”后，对话框显示红字“未找到”，状态栏同步提示，不再出现“点了没反应”的情况。"
             "同类问题还出现过两次，也都是通过运行验证发现并修改的：一是 AI 用 QMessageBox::warning(…, QMessageBox::Save | "
             "Discard | Cancel) 生成确认框，运行时按钮显示为英文 Save/Discard/Cancel；二是 AI 在 .ui 文件中用文字为“|”的"
             " Action 表示菜单分隔线，uic 生成的只是普通菜单项，运行时菜单里出现一行“|”。前者改为 addButton() 指定中文"
             "按钮（封装成 showMessageBox()），后者改为 Designer 原生的 <addaction name=\"separator\"/> 写法。")

    # =====================================================================
    # 15. 边界与异常测试
    # =====================================================================
    add_heading(body_cell, "15. 边界与异常场景测试")

    add_body(body_cell,
             "除功能截图外，按模板要求选取了 5 个边界或异常场景逐个测试。测试方法是在程序运行状态下按表中的操作执行，"
             "观察程序现象并记录原因；表格最后一列是修改后的最终表现（图 2-18～图 2-21 为对应截图，"
             "“查找未找到”的截图见图 2-13）。")

    tbl(["#", "场景", "输入 / 操作", "程序现象", "原因分析与修改"],
        [["1", "关闭未保存的文件", "打开样例文本.txt，在末尾输入一行后点击关闭窗口",
          "弹出“未保存的修改”对话框，可选择保存/不保存/取消",
          "closeEvent 默认直接关闭。增加 maybeSave()：保存则写盘后退出，不保存直接退出，取消则 event->ignore()"],
         ["2", "打开不存在的文件", "文件→打开，指定 演示数据\\不存在.txt",
          "弹出“打开失败：文件不存在…”，原文档保持不变",
          "原先直接 QFile::open 会失败且提示笼统。改为先判断 QFileInfo::exists()，再区分是文件夹、无权限还是打开失败"],
         ["3", "打开二进制文件", "打开 演示数据\\图片数据.bin（含 NUL 字节）",
          "提示“包含二进制数据，可能不是纯文本文件”，可选择继续打开或取消",
          "文本控件会把二进制内容显示成乱码。增加 raw.contains('\\0') 检测，并让用户确认后再解码"],
         ["4", "保存到不存在的目录", "另存为 演示数据\\不存在的目录\\输出.txt",
          "弹出“保存失败：无法写入文件…原因：系统找不到指定的路径”，路径与修改状态不变",
          "缺少写失败分支时界面会显示“已保存”但实际没写盘。增加 QFile::open 与 QTextStream::status() 双重判断"],
         ["5", "查找不存在的字符串", "查找 QWidgetStack",
          "对话框红字“未找到”，状态栏提示“查找：未找到…”",
          "原实现查不到时静默返回。增加未找到分支，并保留回绕提示以区分“已回绕”和“确实不存在”"]],
        [0.3, 1.0, 1.7, 1.8, 2.15],
        "边界与异常场景测试记录")

    fig("15_unsaved_close_prompt.png", "场景 1：关闭未保存的文件时提示保存，选择“取消”窗口不关闭")

    fig("16_open_missing_file.png", "场景 2：打开不存在的文件，提示具体路径且不破坏当前文档")

    fig("17_open_binary_file.png", "场景 3：打开含 NUL 字节的文件时提示可能不是纯文本，由用户决定是否继续")

    fig("18_save_error.png", "场景 4：另存到不存在的目录时提示失败原因，路径与“未保存”状态保持不变")

    # =====================================================================
    # Github 日志
    # =====================================================================
    add_heading(body_cell, "Github 日志")

    add_body(body_cell,
             "本次实验的代码与素材提交在源码仓库 https://github.com/zi-67/QtCourse 的 main 分支上，提交过程按“工程实现 → "
             "自动化截图与测试素材 → 实验报告”分阶段进行，便于回溯每个阶段的改动。提交日志如下：")

    log = git_log_text()
    add_code(body_cell, log if log else "(git log 输出)")

    add_body(body_cell,
             "上面是工程实现与测试素材两个提交；本报告文档本身作为同一个仓库的下一个提交"
             "《实验2：按模板完成实验报告（截图、代码、AI 辅助过程与边界测试）》一并归档，"
             "因此克隆仓库后可以直接对照本报告查看对应版本的代码与截图。")

    # =====================================================================
    # 测试结果（视频）
    # =====================================================================
    add_heading(body_cell, "测试结果")

    add_body(body_cell,
             "按模板要求录制了测试视频 实验2测试视频.mp4（1600×1048，时长约 40 秒），逐项演示程序的主要功能。"
             "视频不是手工录制后剪辑的：画面由 tools/shots 中的自动化驱动按固定脚本逐帧抓取，再由脚本编码成 MP4，"
             "操作序列依次为打开文件、修改后标题出现 *、保存与另存为、新建、查找（含未找到）、单个替换与全部替换、"
             "撤销/重做、未保存关闭提示、打开不存在的文件、打开二进制文件、保存失败、隐藏工具栏与行号、定时自动保存。"
             "每个步骤在画面底部有中文标题条，可以直接对照本报告的章节查看。")

    add_body(body_cell,
             "视频之外还保留了两份可复现的材料：一是 screenshots 目录下的 22 张原始截图（本报告插图均由它们裁边缩放得到）；"
             "二是 演示数据 目录中的样例文本、二进制样本等测试数据。重新生成截图只需运行：")

    add_code(body_cell, """# 生成截图（输出目录、演示数据目录）
TextEditorShots.exe ..\\..\\screenshots ..\\..\\演示数据
# 同时录制视频帧
TextEditorShots.exe ..\\..\\screenshots ..\\..\\演示数据 --record ..\\..\\_frames""")

    add_body(body_cell,
             "测试结论：10 项功能全部通过；5 个边界/异常场景均给出明确提示，且不会破坏当前文档或误报保存成功；"
             "撤销/重做、剪切/复制/粘贴的使能状态在选中、输入、剪贴板变化后均能正确刷新。")

    # =====================================================================
    # 实验总结
    # =====================================================================
    add_heading(body_cell, "实验总结")

    add_body(body_cell,
             "本次实验从零完成了一个多窗口文本编辑器，覆盖界面设计、Action 组织、文件读写、编辑操作、格式设置、"
             "查找替换、行号显示与定时自动保存。过程中最大的体会是：“窗口标题、修改标记、按钮使能”这类看起很小的"
             "交互细节，才是决定程序“像不像一个真正的编辑器”的地方，而这些细节几乎都依赖信号与槽把状态同步起来，"
             "而不是靠某个函数里的一行 setText()。")

    add_body(body_cell,
             "出错最多的三处都与 Qt 的“隐式约定”有关。第一处是查找起点：QTextDocument::find() 在有选区时从光标位置"
             "而不是选区末尾开始，必须显式算 from，否则连续查找会原地踏步（详见第 14 步）。第二处是 .ui 中的菜单分隔线："
             "用文字为“|”的 Action 表示分隔线在 Designer 里看着没问题，uic 生成的却是普通菜单项，运行时菜单里会多出一行“|”，"
             "正确写法是 <addaction name=\"separator\"/>。第三处是 QMessageBox 的标准按钮：没有安装 qtbase_zh_CN.qm 时"
             "按钮显示英文，最终用 addButton() 指定中文按钮解决。这三处都不是“编译错误”，只有实际运行、逐项点开菜单"
             "才能发现。")

    add_body(body_cell,
             "AI 在这次实验中主要提供了三类帮助：一是生成可用的代码骨架（Action 连接、行号栏绘制、对话框布局），"
             "省去了大量查文档的时间；二是解释 API 语义，帮助快速定位问题方向；三是提供多种实现方案的对比。"
             "但 AI 的输出不能直接当作结论：它给出的“有选区时从选区起点开始”的解释与实测不符，生成的确认框按钮是英文，"
             "生成的 .ui 分隔线写法也不被 uic 识别。凡是涉及 Qt 版本差异、.ui/uic 行为、平台本地化的部分，"
             "都必须以实际运行结果为准；我采用的验证方法是“最小复现 + 逐步观察”，即先构造一个能稳定复现问题的最小场景，"
             "再逐次修改并用同一操作序列复测。")

    add_body(body_cell,
             "另外还有一个值得记录的教训：我在用脚本批量修改源文件时，一次误用系统默认编码读写，把 mainwindow.cpp 中的"
             "中文注释整体变成了乱码，最后只能重新生成该文件。此后所有脚本读写都显式指定 UTF-8。这件事说明，"
             "使用 AI 或脚本代替手工编辑时，文件编码、换行符这类“看不见的东西”同样需要验证，不能只看编译是否通过。")

    add_body(body_cell,
             "不足与后续改进：目前只支持纯文本，没有语法高亮与行号断点；查找不支持正则表达式与整词边界以外的条件；"
             "自动保存只写回原文件，没有保留历史版本；打开大文件（>10 MB）时一次性读入内存，未做分块加载。"
             "后续可以在此基础上增加语法高亮（QSyntaxHighlighter）、标签页多文档、编码选择（UTF-8/GBK 另存）以及"
             "最近打开文件列表，使编辑器更接近实用工具。")

    document.save(OUTPUT)
    print("已保存:", OUTPUT)
    print("图片数:", figures[0], "表格数:", tables[0])
    return OUTPUT


def verify(path):
    document = Document(path)
    table = document.tables[0]
    cell = table.rows[4].cells[0]
    text = "\n".join(p.text for p in cell.paragraphs)
    images = len(document.inline_shapes)
    print("段落数:", len(cell.paragraphs), "内联图片:", images, "表格:", len(cell.tables))
    print("正文字符数:", len(text))
    for keyword in ("实验步骤及结果", "findTextFrom", "promote", "Github 日志", "实验总结"):
        print(f"包含 {keyword!r}:", keyword in text)


if __name__ == "__main__":
    prepared = prepare_images()
    path = build(prepared)
    verify(path)
