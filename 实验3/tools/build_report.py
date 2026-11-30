# -*- coding: utf-8 -*-
"""按实验报告模板生成《实验3-QtSQL数据库模块与View-Model结构的使用》完成稿。

做法与实验1、实验2一致：
  1. 以任务书模板 docx 为底稿，保留封面、基本信息表与“实验目标/实验条件/实验内容”；
  2. 把“实验步骤及结果：”之后的占位内容整体替换为本次实验的真实过程；
  3. 截图统一裁边、缩放后插入；代码块从工程源文件中按标记抽取，保证与提交的代码一致；
  4. 生成后重新打开文档，校验段落数、图片数与关键文字。
"""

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
LAB = os.path.join(ROOT, "实验3")
PROJECT = os.path.join(LAB, "HospitalSystem")
TEMPLATE = os.path.join(LAB, "实验3-QtSQL数据库模块与View-Model结构的使用_2026秋.docx")
OUTPUT = os.path.join(LAB, "实验3-QtSQL数据库模块与View-Model结构的使用_2026秋-完成.docx")
SHOTS = os.path.join(LAB, "screenshots")
FIGDIR = os.path.join(LAB, "报告插图")

BODY_FONT = "宋体"
CODE_FONT = "Consolas"
BODY_SIZE = 12
CODE_SIZE = 9

_current_document = None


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

        # 程序窗口截图：裁掉窗口外的桌面残影；对话框截图（26）保持原样
        if width > 1200:
            image = image.crop((10, 12, width - 10, height - 10))

        target_width = 1600
        if image.width > target_width:
            ratio = target_width / image.width
            image = image.resize((target_width, int(image.height * ratio)), Image.LANCZOS)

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
    ppr.insert_element_before(borders, *_PPR_AFTER_PBDR)

    shading = OxmlElement("w:shd")
    shading.set(qn("w:val"), "clear")
    shading.set(qn("w:color"), "auto")
    shading.set(qn("w:fill"), "F6F8FA")
    ppr.insert_element_before(shading, *_PPR_AFTER_SHD)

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
def code_snippet(relative_path, start_marker, end_marker, comment=None):
    path = os.path.join(PROJECT, relative_path)
    with open(path, encoding="utf-8") as handle:
        lines = handle.read().splitlines()

    start = next((i for i, line in enumerate(lines) if start_marker in line), None)
    if start is None:
        raise RuntimeError(f"{relative_path} 中未找到起始标记 {start_marker}")

    end = len(lines) - 1
    for i in range(start + 1, len(lines)):
        if end_marker in lines[i]:
            end = i
            break
    if end - start > 40:
        raise RuntimeError(
            f"{relative_path} 代码片段过长（{end - start + 1} 行），检查结束标记：{end_marker}")

    snippet = "\n".join(lines[start:end + 1])
    snippet = snippet.replace("\t", "    ")
    if comment:
        snippet = comment + "\n" + snippet
    return snippet


def git_log_text():
    try:
        result = subprocess.run(
            ["git", "-C", ROOT, "log", "--oneline", "--decorate", "-n", "8", "--", "实验3"],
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

    title_paragraph = document.paragraphs[1]
    if title_paragraph.text.strip() == "实验报告模板":
        for run in title_paragraph.runs:
            run.text = ""
        title_paragraph.runs[0].text = "实验报告"

    table = document.tables[0]
    info = {(1, 1): "刘梓敬", (1, 3): "2024414290421", (1, 5): "软件四班",
            (2, 3): "2026-11-30"}
    for (row, col), value in info.items():
        cell = table.rows[row].cells[col]
        paragraph = cell.paragraphs[0]
        if not paragraph.runs:
            paragraph.add_run("")
        paragraph.runs[0].text = value
        _set_run_font(paragraph.runs[0], BODY_FONT, 10)

    body_cell = table.rows[4].cells[0]

    # 软件条件改为实际环境
    for paragraph in body_cell.paragraphs:
        if paragraph.text.startswith("软件条件"):
            paragraph.runs[0].text = (
                "软件条件：Qt 6.7.2（MinGW 11.2.0 64 位编译套件）、Qt Creator 20.0.1、"
                "Git 2.55、Windows 11；数据库使用 Qt 自带的 QSQLITE 驱动，未额外安装其他数据库服务"
            )
            for run in paragraph.runs[1:]:
                run.text = ""

    # 在参考资料末尾补源码仓库地址
    from docx.text.paragraph import Paragraph

    last_reference = None
    for paragraph in body_cell.paragraphs:
        if paragraph.text.strip().startswith("https://github.com/aliemre/book-manager"):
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
            "源码仓库：https://github.com/zi-67/QtCourse （实验3/HospitalSystem 目录）")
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
    global _current_document
    _current_document = document

    def fig(shot, caption, width=6.3):
        figures[0] += 1
        add_figure(body_cell, prepared[shot], f"图 3-{figures[0]}  {caption}", width)

    def tbl(headers, rows, widths, caption, font_size=9.5):
        tables[0] += 1
        add_table(body_cell, headers, rows, widths, f"表 3-{tables[0]}  {caption}", font_size)

    # =====================================================================
    add_heading(body_cell, "一、实验环境与工程结构", 1)
    add_body(body_cell,
             "本实验在 Qt Creator 中新建 Qt Widgets Application 工程 hospitalsystem.pro，"
             "完整源码位于源码仓库的 实验3/HospitalSystem 目录，提交到 GitHub 后即为本次实验的交付物之一。"
             "程序启动后在应用目录自动创建 SQLite 数据库 hospital.db，首次运行时建表并写入演示数据，"
             "因此教师在自己的机器上直接运行可执行文件，就能得到与报告截图完全一致的数据。")
    add_body(body_cell,
             "工程按“数据库访问层—界面层—对话框”三层拆分，主程序与生成本报告截图的自动化程序通过 "
             "hospitalsystem.pri 共用同一份源文件，所以截图中的每一次点击都走正式代码路径。")

    tbl(["文件", "类型", "职责"],
        [["hospitalsystem.pro / .pri", "qmake 工程", "声明 Qt sql/widgets 模块、源文件与资源"],
         ["database.h / .cpp", "数据库层（单例）", "打开连接、建表、写入种子数据、写操作日志、口令散列"],
         ["mainwindow.h / .cpp", "主窗口", "登录页与主框架的堆栈切换、6 个功能页、患者/医生/科室的增删改查"],
         ["patientdialog.h / .cpp", "对话框", "患者录入与校验（身份证校验码、手机号、日期、唯一性）"],
         ["doctordialog.h / .cpp", "对话框", "医生录入，科室下拉框的数据来自 departments 表"],
         ["departmentdialog.h / .cpp", "对话框", "科室录入与修改"],
         ["delegates.h / .cpp", "自定义代理", "性别列的 QComboBox 下拉编辑器"],
         ["apptheme.h", "界面样式", "约 200 行极简 QSS：白底、细边框、单一强调色"],
         ["resources.qrc + icons/*.png", "资源", "程序窗口图标（界面不使用装饰性图标）"]],
        [1.9, 1.35, 3.25], "工程文件与职责划分")

    # =====================================================================
    add_heading(body_cell, "二、设计数据库", 1)
    add_body(body_cell,
             "任务书要求在 Navicat 中设计数据库表。本机未安装 Navicat，也没有可用的 MySQL 服务，"
             "因此改用“先写标准 SQL DDL、再由程序在 SQLite 中执行”的方式完成建库：字段、主键、外键与约束"
             "完全按任务书给出的 E-R 图设计，并用程序内“数据查询”页执行 PRAGMA 与 SELECT 语句验证结果。"
             "这样得到的表结构与在 Navicat 里建表等价，也便于随源码一起提交。")
    add_body(body_cell,
             "E-R 图收敛后的实体关系为：一个科室有多名医生（departments 1—N doctors），"
             "医生通过 dept_id 外键引用科室；patients 独立保存患者档案；users 保存登录账号；"
             "logs 记录操作轨迹（用户名不是外键，便于保留已删除账号的历史记录）。"
             "主键统一使用自增整数（INTEGER PRIMARY KEY AUTOINCREMENT），身份证号固定 18 位并加 UNIQUE 约束，"
             "手机号 11 位，身高、体重使用 REAL 以便保存小数。")

    tbl(["表名", "字段", "约束与说明"],
        [["users", "id, fullname, username, password, role, created_at",
          "username 唯一；password 存 SHA-256(\"hospital::\"+明文)，不存明文"],
         ["departments", "id, code, name, location, phone",
          "code、name 均唯一，避免重复建科室"],
         ["patients", "id, id_card, name, sex, dob, height, weight, mobile, age, created_at",
          "id_card 唯一；sex 用 CHECK 限制为“男/女”；created_at 默认当前时间"],
         ["doctors", "id, emp_no, name, dept_id, title, phone",
          "emp_no 唯一；dept_id 外键引用 departments(id)"],
         ["logs", "id, username, event, detail, created_at",
          "登录、增删改查都写一条，按时间倒序展示"]],
        [1.1, 2.6, 2.8], "数据库表结构")

    add_body(body_cell,
             "建表语句由 Database::createTables() 用 QStringList 保存并逐条执行。以 patients 表为例，"
             "其余 users、departments、doctors、logs 四张表与三个索引写法相同，完整代码见 database.cpp：")
    add_code(body_cell, code_snippet(
        "database.cpp",
        "CREATE TABLE IF NOT EXISTS patients (",
        "created_at TEXT NOT NULL DEFAULT",
        comment="// database.cpp：patients 表（字段与任务书 E-R 图对应）"))

    add_body(body_cell,
             "打开数据库时先确认目录存在且可读写，再注册 QSQLITE 连接；连接成功后用 PRAGMA 打开外键约束，"
             "随后建表并写入种子数据，任何一步失败都把原因回传给界面：")
    add_code(body_cell, code_snippet(
        "database.cpp",
        "m_db = QSqlDatabase::addDatabase(QStringLiteral(\"QSQLITE\")",
        "pragma.exec(QStringLiteral(\"PRAGMA foreign_keys = ON\"));",
        comment="// database.cpp：注册连接、打开外键约束"))

    # =====================================================================
    add_heading(body_cell, "三、设计初步 UI", 1)
    add_body(body_cell,
             "界面采用左侧浅色导航栏 + 右侧内容区的简洁布局：全白背景、细边框、单一蓝色强调色，"
             "不使用阴影、渐变和装饰性图标。登录页是一个居中的白色卡片，顶部为系统名称，"
             "中间是用户名、密码与登录按钮，卡片底部固定显示开发者姓名、学号与班级，"
             "满足任务书“在界面某个位置添加开发者学号和姓名”的要求。主界面顶部显示当前登录用户与数据库连接状态，"
             "底部状态栏实时提示操作结果。")
    fig("01_login_page.png", "登录页：开发者信息、演示账号与数据库连接状态一目了然")
    add_body(body_cell,
             "患者管理页由三部分组成：工具栏（关键字输入框、查询、重置、新增患者、修改、删除以及右侧的记录数）、"
             "表头固定、整行选中的表格、以及查询无结果时显示的空白提示页。工具栏全部用代码创建，"
             "通过 QToolBar::addWidget 放入输入框与按钮，通过 QAction 绑定操作，符合“代码化定制工具栏”的要求。")
    fig("04_patients_main.png", "患者管理页：工具栏、表格与记录数统计")

    # =====================================================================
    add_heading(body_cell, "四、实现界面切换", 1)
    add_body(body_cell,
             "界面切换用两层 QStackedWidget 实现：外层 rootStack 只有“登录页”和“主框架”两页，登录成功后切到主框架、"
             "退出登录时切回登录页；内层 pages 存放患者管理、医生管理、科室管理、操作日志、数据查询、关于本系统 6 个页面，"
             "由左侧 QListWidget 的行号驱动。这样“登录/未登录”和“功能页之间”的切换互不干扰，代码也更好维护。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "void MainWindow::onNavChanged(int row)",
        "m_pageTitle->setText(QString::fromUtf8(kPageTitles[row]));",
        comment="// mainwindow.cpp：导航栏行号与页面索引联动"))
    add_body(body_cell,
             "患者页内部还有一个小堆栈：有数据时显示表格，查询无结果时显示“没有找到符合条件的患者”的空白页，"
             "避免出现一张只有表头的空表格。")

    # =====================================================================
    add_heading(body_cell, "五、添加数据库支持", 1)
    add_body(body_cell,
             "数据库访问集中在 Database 单例中：instance() 返回唯一对象，open() 负责连接与建库，"
             "createTables() 执行 DDL，seedData() 在一个事务里写入 3 个账号、6 个科室、6 名医生、12 名患者，"
             "log() 统一写操作日志。界面层不直接持有 QSqlDatabase 连接，只调用这些接口。")
    add_body(body_cell,
             "连接失败是必须处理好的异常：程序会弹出说明框，列出数据库路径、错误原因、当前已加载的 SQL 驱动以及三条排查建议，"
             "同时把登录按钮置灰，避免用户在无数据库的情况下继续操作。")
    fig("26_db_error.png", "数据库连接失败时的提示：路径、错误原因与已加载的 SQL 驱动")
    fig("27_db_disabled.png", "连接失败后登录页显示红色状态并禁用登录按钮", 6.5)

    # =====================================================================
    add_heading(body_cell, "六、实现登录控制", 1)
    add_body(body_cell,
             "登录校验分三步：先判断数据库是否可用，再用参数化查询按用户名取记录，最后比较口令散列。"
             "“用户名不存在”和“密码错误”给出不同提示，两次失败都会写入 logs 表，便于事后审计；"
             "校验通过后记录当前用户与角色，切到主框架并刷新所有页面数据。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "SELECT fullname, password, role FROM users WHERE username = ?",
        "return fail(QStringLiteral(\"密码错误，请重新输入。\"));",
        comment="// mainwindow.cpp：区分“用户名不存在”与“密码错误”"))
    fig("02_login_error_username.png", "用户名不存在时的提示，登录按钮保持可用", 5.6)
    fig("03_login_error_password.png", "密码错误时的提示，与上一种情况区分开", 5.6)

    # =====================================================================
    add_heading(body_cell, "七、实现患者信息列表显示、查询和删除", 1)
    add_body(body_cell,
             "患者列表用 QSqlTableModel 绑定 patients 表，编辑策略设为 OnFieldChange（单元格编辑后立即写库），"
             "按 id 倒序排列，新增的记录会出现在第一行；表头文字、列宽与只读列在 configurePatientModel() 中统一设置，"
             "性别列再挂上自定义代理。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "void MainWindow::configurePatientModel()",
        "m_patientView->setColumnWidth(column, widths.at(column));",
        comment="// mainwindow.cpp：QSqlTableModel + 自定义代理"))

    add_body(body_cell,
             "查询时先用参数化 QSqlQuery 在姓名、身份证号、手机号三个字段上做 LIKE 匹配，拿到命中的主键列表后，"
             "再让模型按 id IN (...) 过滤显示。这样既避免了把用户输入直接拼进 SQL 造成注入，又保留了视图的可编辑性；"
             "关键字里的 % 与 _ 会被转义，按字面意思匹配。没有命中时把过滤条件设为 1 = 0 并切到空白页。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "WHERE name LIKE ? ESCAPE",
        "m_patientModel->setFilter(QStringLiteral(\"id IN (%1)\").arg(ids.join(QLatin1Char(','))));",
        comment="// mainwindow.cpp：参数化查询 + 主键回填过滤"))
    fig("05_search_result.png", "按姓名关键字查询“李”，命中 1 条并提示筛选结果数")
    fig("06_search_empty.png", "查询无结果：显示空白提示页，记录数为 0", 6.2)

    add_body(body_cell,
             "删除前用 QMessageBox 二次确认，并在提示中带上姓名与身份证号，防止误删；确认后 removeRow() 与 submitAll() 一起使用，"
             "失败则 revertAll() 回滚并用友好文案提示，成功后重新 select() 刷新列表、更新记录数并写日志。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "bool ok = m_patientModel->removeRow(row);",
        "QStringLiteral(\"%1 / %2\").arg(name, card));",
        comment="// mainwindow.cpp：删除 + 提交 + 失败回滚"))
    fig("14_delete_confirm.png", "删除前的二次确认，提示中带姓名与身份证号", 5.6)
    fig("15_delete_done.png", "删除完成：状态栏提示，记录数从 13 变为 12")

    # =====================================================================
    add_heading(body_cell, "八、实现患者信息的添加和修改", 1)
    add_body(body_cell,
             "新增与修改共用一个 PatientDialog，用 Add / Edit 两种模式区分标题与初始数据。对话框只负责收集与校验输入，"
             "返回一条 QSqlRecord；真正的写库由主窗口调用模型的 insertRecord()/setRecord() 完成，"
             "成功后再 select() 并重新定位到被修改的那一行。")
    add_code(body_cell, code_snippet(
        "patientdialog.cpp",
        "bool PatientDialog::isValidIdCard(const QString &card, QString *reason)",
        "return true;",
        comment="// patientdialog.cpp：按 GB 11643 校验 18 位身份证末位"))

    add_body(body_cell,
             "姓名、身份证号、手机号是必填项；身份证号要求 18 位并校验末位校验码，同时在界面层先 SELECT 一次给出"
             "“已存在（患者：某某）”的友好提示，数据库的 UNIQUE 约束作为最后防线；手机号用正则 ^1[3-9]\\d{9}$ 校验；"
             "出生日期不能晚于今天，年龄按出生日期自动计算并只读显示。")
    fig("07_add_validation.png", "新增患者：身份证号校验码错误时的提示", 5.6)
    fig("08_add_duplicate.png", "新增患者：身份证号已存在（与已有患者重复）时的提示", 5.6)
    fig("09_add_dialog.png", "新增患者对话框：字段、下拉框与自动计算的年龄", 5.6)
    fig("10_add_success.png", "新增成功：新记录出现在列表首行，记录数变为 13")

    add_body(body_cell,
             "修改时把当前行的 QSqlRecord 回填到对话框，保存后按身份证号重新定位并选中该行，"
             "状态栏提示“已保存患者“李文博”的修改，表格已刷新”，保证界面与数据库一致。")
    fig("11_edit_dialog.png", "修改患者：对话框回填了原有数据", 5.6)
    fig("12_edit_saved.png", "修改保存后表格立即刷新：身高、体重、手机号已更新")

    add_body(body_cell,
             "性别列使用自定义代理 SexDelegate：createEditor() 返回一个只有“男/女”两项的 QComboBox，"
             "setEditorData() 把单元格当前值设为下拉框的当前项，setModelData() 再把选择结果写回模型。"
             "编辑后模型立即把新值提交到数据库，列表与库中数据同时变化。")
    add_code(body_cell, code_snippet(
        "delegates.cpp",
        "QWidget *SexDelegate::createEditor",
        "model->setData(index, combo->currentText(), Qt::EditRole);",
        comment="// delegates.cpp：性别下拉代理"))
    fig("13_sex_delegate.png", "双击性别单元格弹出下拉框，选择“女”后立即写库")

    # =====================================================================
    add_heading(body_cell, "九、选做功能：医生、科室、操作日志与通用查询", 1)
    add_body(body_cell,
             "医生管理用 QSqlRelationalTableModel，通过 setRelation() 把 dept_id 关联到 departments.name，"
             "并配合 QSqlRelationalDelegate，使表格里直接显示科室名称、编辑时自动变成科室下拉框；"
             "新增医生时同样从 departments 表读取科室列表，避免出现“科室不存在”的脏数据。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "m_doctorModel->setRelation(",
        "m_doctorModel->select();",
        comment="// mainwindow.cpp：关联模型显示科室名称"))
    fig("16_doctors_page.png", "医生管理：dept_id 显示为科室名称")
    fig("17_doctor_dialog.png", "新增医生：科室下拉框的数据来自 departments 表", 5.6)
    fig("18_doctor_added.png", "医生新增成功，列表刷新")

    add_body(body_cell,
             "科室管理用 QSqlTableModel 直接读写，删除前先统计该科室下的医生数量，"
             "有医生归属时拒绝删除并说明原因，避免产生孤立的外键引用。")
    fig("19_departments_page.png", "科室管理：科室编码、名称、位置与电话")
    fig("20_dept_delete_block.png", "删除仍有医生的科室被拒绝，并提示先转移医生", 5.6)

    add_body(body_cell,
             "操作日志页用 QSqlQueryModel 展示 logs 表，按时间倒序，登录成功/失败、新增、修改、删除、退出登录都会留下记录，"
             "可以按用户名或事件关键字检索。数据查询页则提供一个只读 SQL 窗口，用 QSqlQuery 执行用户输入的语句，"
             "为保护数据只允许 SELECT / WITH / PRAGMA 开头，其他语句直接拒绝并提示。")
    add_code(body_cell, code_snippet(
        "mainwindow.cpp",
        "const QString lower = sql.toLower();",
        "m_sqlModel->setQuery(std::move(query));",
        comment="// mainwindow.cpp：只读 SQL 与结果集绑定"))
    fig("21_logs_page.png", "操作日志：登录、增删改查与退出全部落库")
    fig("22_sql_result.png", "数据查询：多表 JOIN 统计各科室医生人数")
    fig("23_sql_rejected.png", "非 SELECT 语句被拒绝，保护数据不被误改", 6.2)
    fig("24_about_page.png", "关于本系统：开发者学号姓名与数据库概况")
    fig("25_login_after_logout.png", "退出登录后回到登录页，会话结束")

    # =====================================================================
    add_heading(body_cell, "十、GitHub 日志", 1)
    add_body(body_cell,
             "本次实验的代码、截图、测试视频与报告都提交到 https://github.com/zi-67/QtCourse，"
             "目录为 实验3。提交信息按“工程 → 截图/测试 → 报告”分步书写，便于回溯每一步改动：")
    add_code(body_cell, git_log_text() or "（未能读取 git 日志）")

    # =====================================================================
    add_heading(body_cell, "十一、测试结果", 1)
    add_body(body_cell,
             "测试视频“实验3测试视频.mp4”随报告一起提交，时长约 46 秒，内容为一次完整的连续操作："
             "登录（含一次错误密码）→ 患者列表 → 关键字查询 → 查询无结果 → 新增患者（含身份证校验码错误与重复登记两次异常）"
             "→ 修改患者 → 性别下拉代理 → 删除并确认 → 医生管理 → 科室删除被拒 → 操作日志 → 只读 SQL 查询与被拒 → 关于页 → 退出登录。"
             "视频中每一步都带字幕说明，能清楚看到操作前后表格记录数、状态栏提示与数据库内容的变化。")
    add_body(body_cell,
             "除视频外，还用自动化驱动在每一步之后直接查询数据库，把结果写入“演示数据/验证日志.txt”，"
             "用数据核对界面显示是否与库中内容一致。以下测试用例均来自该日志与对应截图。")

    tbl(["编号", "测试场景", "操作与输入", "预期结果", "实际结果"],
        [["T1", "用户名不存在", "输入 lisi / 123456 登录",
          "提示用户名不存在，不放行", "通过：登录页红字提示，logs 记录“登录失败/用户名不存在”"],
         ["T2", "密码错误", "输入 admin / 111111 登录",
          "提示密码错误，与 T1 区分", "通过：提示“密码错误”，日志记录“登录失败/密码错误”"],
         ["T3", "身份证校验码错误", "新增患者，身份证号末位改错",
          "拒绝保存并给出应为的正确末位", "通过：提示“校验码不正确（应为 X）”，对话框不关闭"],
         ["T4", "身份证号重复", "新增患者，身份证号与已有记录相同",
          "拒绝保存并指出已存在的患者", "通过：提示“已存在（患者：李文博）”"],
         ["T5", "查询无结果", "关键字输入“不存在的人”后查询",
          "显示空白提示页，记录数为 0", "通过：切换空白页，提示“未找到匹配记录”"],
         ["T6", "新增后刷新", "新增李文博（441900199508123451）",
          "列表首行出现新记录，记录数 +1", "通过：库中 12→13，界面 13 条，新记录在首行"],
         ["T7", "修改后刷新", "把身高改为 181.5、体重 72、手机号 13800138098",
          "表格立即显示新值，库中一致", "通过：SELECT 校验为 181.5 / 72.0 / 13800138098"],
         ["T8", "自定义代理写库", "双击性别单元格，下拉选择“女”后回车",
          "单元格变“女”，库中同步", "通过：代理提交前为“男”，提交后 SELECT 为“女”"],
         ["T9", "删除确认与刷新", "选中记录点删除，确认框里选“是”",
          "删除后记录数 -1，不可恢复", "通过：13→12 条，状态栏与日志同步"],
         ["T10", "科室仍有医生时删除", "删除儿科（有医生周敏）",
          "拒绝删除并说明原因", "通过：提示先转移该科室医生"],
         ["T11", "只读 SQL 保护", "在数据查询页执行 DELETE FROM patients",
          "拒绝执行，数据不变", "通过：提示只允许 SELECT / WITH / PRAGMA"],
         ["T12", "数据库连接失败", "把数据目录改成不存在的 Z:\\hospital_not_exist\\data",
          "弹框说明原因，登录按钮禁用", "通过：提示路径、错误与驱动列表，登录被禁用"]],
        [0.55, 1.55, 1.85, 1.35, 1.85], "数据与异常场景测试用例", 8.5)

    add_body(body_cell,
             "自动化驱动还顺手记下了一个容易被忽略的细节：新增患者时如果只提交对话框里的字段，"
             "created_at 为空会触发 NOT NULL 约束而失败；修改后表格若不重新 select()，界面上仍显示旧值。"
             "这两点在正式程序中分别用“显式补 created_at”和“提交后 select() + 重新选中”解决，测试用例 T6、T7 就是用来盯住它们的。")

    # =====================================================================
    add_heading(body_cell, "十二、AI 辅助开发过程记录", 1)
    add_body(body_cell,
             "问题：在 QSqlTableModel 上按关键字过滤患者时，最初直接把用户输入拼进 setFilter()，"
             "结果输入带引号或 % 的关键字就报 SQL 语法错误，也无法在多个字段上同时匹配。")
    add_body(body_cell,
             "提示词（节选）：“Qt6 里 QSqlTableModel 要实现按姓名/身份证/手机号模糊查询，"
             "要求防止 SQL 注入、查询结果仍然可以在表格里直接编辑，给出实现思路和代码。”")
    add_body(body_cell,
             "AI 给出的方案：用 QSqlQuery 参数化查询先在三个字段上 LIKE 匹配，取出命中的 id 列表，"
             "再用 model->setFilter(\"id IN (...)\") 过滤模型；同时提醒对 % 和 _ 做转义。"
             "这套思路被采用，代码见第七节。")
    add_body(body_cell,
             "运行与数据验证：按方案实现后，用关键字“李”查询命中 1 条，用“不存在的人”查询切到空白页，"
             "再直接 SELECT 数据库核对，结果一致；随后发现两个 AI 方案没有覆盖的问题。")
    add_body(body_cell,
             "发现的问题一：新增患者时调用 insertRecord() 抛“NOT NULL constraint failed: patients.created_at”。"
             "原因是 AI 给出的插入代码只提交了对话框中的业务字段，没有处理建表时声明的 created_at。"
             "自己的修改：在 addPatient() 中显式 append 一个当前时间的 created_at 字段，同时把建表语句的该列"
             "加上 DEFAULT (datetime('now','localtime'))，两层保证都不会漏。")
    add_body(body_cell,
             "发现的问题二：用自动化脚本演示性别下拉代理时，选择“女”后日志里仍然是“男”。"
             "排查后确认不是代理代码的问题，而是模拟按键时下拉框没有获得焦点，QStyledItemDelegate 的 eventFilter 收不到回车，"
             "commitData 信号没有发出，setModelData() 自然没被调用。自己的修改：先 hidePopup() 再 setFocus()，"
             "然后发送回车，代理提交成功，SELECT 校验结果为“女”（测试用例 T8）。")
    add_body(body_cell,
             "结论：AI 生成的数据库访问代码在“主路径”上通常可用，但边界条件（非空默认值、代理提交时机、"
             "过滤后的界面刷新）需要自己用数据去验证。本实验对每条 AI 建议都保留了“执行 SQL 核对结果”这一步，"
             "没有只凭界面显示就判定功能正确。")

    # =====================================================================
    add_heading(body_cell, "十三、实验总结", 1)
    add_body(body_cell,
             "本次实验把 View/Model 结构、Qt SQL 模块和自定义代理串成了一个可用的桌面程序。"
             "最直接的体会是“模型负责数据、视图负责显示、代理负责编辑方式”这条分工线：患者表用 QSqlTableModel "
             "配合 OnFieldChange，单元格改完立即入库；医生表换成 QSqlRelationalTableModel 后，dept_id 自动变成科室名称，"
             "连编辑器都由 QSqlRelationalDelegate 提供；性别列只写了 30 行代理代码，就得到了下拉选择而不是自由输入。"
             "三者组合起来，界面代码量比手工拼 SQL 少很多，数据一致性也更容易保证。")
    add_body(body_cell,
             "出错最多的不是 SQL 语法，而是“界面看起来对了、数据库其实没变”。"
             "例如新增时漏掉 created_at 会被 NOT NULL 拦下；修改后不重新 select() 会看到旧值；"
             "代理没拿到焦点时选择结果丢失。这些问题在界面上都不明显，只能靠“操作后立刻查库”发现，"
             "因此我养成了每次操作后打印一行 SELECT 结果的习惯，报告里的验证日志就是这么来的。")
    add_body(body_cell,
             "另外，异常处理要写在用户能看到的地方：数据库连不上时不能只写 qDebug，而要弹框说明路径、错误与驱动；"
             "查询无结果时不能留一张空表，而要给空白页；删除要有二次确认，删除有医生的科室要被拒绝。"
             "这些细节决定了程序是“能跑”还是“能交付”。")
    add_body(body_cell,
             "如果继续完善，我会把数据库访问再抽一层 Repository，把界面里的 SQL 全部收拢；"
             "给 logs 表加上分页与按时间范围筛选；再把患者数据导出成 Excel，方便科室做统计。"
             "本次实验的代码与截图已全部提交到 GitHub，可直接复现。")

    document.save(OUTPUT)
    return OUTPUT, figures[0], tables[0]


def verify(path):
    document = Document(path)
    body_cell = document.tables[0].rows[4].cells[0]
    text = body_cell.text
    images = len(document.inline_shapes)
    print("输出：", path)
    print("段落数：", len(body_cell.paragraphs), " 表格数：", len(body_cell.tables), " 插图数：", images)
    for keyword in ["设计数据库", "自定义代理", "GitHub 日志", "测试结果", "AI 辅助开发过程记录", "实验总结"]:
        print(f"  包含“{keyword}”：", keyword in text)


if __name__ == "__main__":
    prepared = prepare_images()
    output, figure_count, table_count = build(prepared)
    print(f"插图 {figure_count} 张，表格 {table_count} 张")
    verify(output)



