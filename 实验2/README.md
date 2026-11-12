# 实验2：简单文本编辑器（Qt Widgets）

本目录是《Qt 应用程序开发》实验二的完整交付内容：可编译运行的文本编辑器、自动生成的运行截图与测试视频，以及按模板完成的实验报告。

## 目录结构

```
实验2/
├─ TextEditor/                      # 工程源码（Qt Widgets Application）
│  ├─ texteditor.pro / .pri         # qmake 工程与共用文件清单
│  ├─ mainwindow.ui                 # Qt Designer 界面：菜单、三个工具栏、状态栏、编辑器
│  ├─ mainwindow.h / .cpp           # 主窗口：Action 连接、文件读写、查找替换、状态同步
│  ├─ codeeditor.h / .cpp           # 从 QPlainTextEdit 派生，带行号栏（promote 使用）
│  ├─ finddialog.h / .cpp           # 查找对话框（非模态）
│  ├─ replacedialog.h / .cpp        # 替换对话框（非模态）
│  ├─ aboutdialog.h / .cpp          # 关于对话框
│  ├─ res.qrc + icons/              # 20 个 32×32 自绘图标
│  └─ tools/shots/                  # 截图/录屏驱动（复用主程序源码，只替换 main）
├─ screenshots/                     # 22 张运行截图（报告插图由它们裁边缩放得到）
├─ 演示数据/                         # 样例文本、二进制样本等测试数据
├─ tools/build_report.py            # 由模板生成实验报告的脚本
├─ 实验2-简单文本编辑器_2026秋-完成.docx   # 实验报告（32 页，含代码与截图）
└─ 实验2测试视频.mp4                  # 测试视频（40 秒，1600×1048）
```

## 编译与运行

```powershell
# Qt 6.7.2 MinGW 环境
$env:PATH = "D:\Qt\6.7.2\mingw_64\bin;D:\Qt\Tools\mingw1120_64\bin;" + $env:PATH
cd TextEditor\build
qmake ..\texteditor.pro
mingw32-make -j8
release\TextEditor.exe
```

## 功能

- 文件：新建、打开、保存、另存为、退出；关闭未保存文件提示；打开异常文件（不存在 / 文件夹 / 无权限 / 二进制）分类提示
- 编辑：撤销、重做、剪切、复制、粘贴、全选，使能状态随选中与剪贴板变化
- 格式：字体、字体颜色、背景颜色、自动换行、显示/隐藏行号
- 视图：工具栏与状态栏显隐；状态栏常驻显示行列号、字符数、修改状态、自动保存状态
- 查找/替换：非模态对话框，支持区分大小写、全字匹配、向上查找、循环查找、未找到提示、全部替换（一次撤销）
- 选做：行号栏（从 QPlainTextEdit 派生 + promote）、定时自动保存（30 秒）

## 重新生成截图、视频与报告

```powershell
# 1) 生成截图（可选 --record 同时录制帧）
TextEditorShots.exe "..\screenshots" "..\演示数据" [--record "..\_frames"]

# 2) 由帧编码视频（OpenCV，见实验报告“测试结果”一节）
# 3) 由模板重新生成报告
python tools\build_report.py
```

报告生成脚本会读取模板 `实验2-简单文本编辑器_2026秋.docx`，保留封面与“实验目标/条件/内容”，把“实验步骤及结果”之后的内容替换为本次实验的真实内容，并从 `screenshots/` 裁边缩放生成插图。
