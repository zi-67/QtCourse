# 实验1：带键盘事件的计算器

Qt Widgets 实现的四则运算计算器，界面用 Qt Designer 的 `calculator.ui` 描述，
逻辑在 `calculator.h/.cpp`，鼠标与键盘共用同一套输入处理逻辑。

- 开发环境：Qt 6.7.2（MinGW 11.2.0 64-bit）+ Qt Creator 16
- 构建方式：qmake（`Calculator.pro`）

## 目录结构

```
实验1/
├── Calculator/               # 计算器工程
│   ├── Calculator.pro        # qmake 工程文件
│   ├── main.cpp              # 程序入口
│   ├── calculator.h          # 主窗口类声明（状态与接口）
│   ├── calculator.cpp        # 计算逻辑、键盘事件、样式交互
│   ├── calculator.ui         # Qt Designer 界面（布局 + 控件属性 + QSS）
│   └── tests/                # Qt Test 自动化测试工程（与主程序共用同一份源码）
│       ├── CalculatorTest.pro
│       └── CalculatorTest.cpp
├── 截图/                     # 报告用运行截图（按开发阶段编号）
├── 测试输出.txt              # 自动化测试运行结果
└── 实验1-带键盘事件的计算器_2026秋-完成.docx   # 实验报告
```

## 编译与运行

```bat
:: 命令行方式（把 qmake 换成 Qt 6.7.2 自带的那个）
cd Calculator
mkdir build && cd build
qmake ..\Calculator.pro
mingw32-make -j8
.\release\Calculator.exe
```

也可以用 Qt Creator 直接打开 `Calculator.pro` → 选择 MinGW 64-bit 套件 → 构建并运行。

## 按键对应关系

| 键盘 | 等价按钮 | 说明 |
| --- | --- | --- |
| `0`～`9` | 数字键 | 主键盘与小键盘都可以 |
| `.` | `.` | 同一操作数只允许一个小数点 |
| `+` `-` `*` `/` | `+` `−` `×` `÷` | 小键盘运算符同样可用 |
| `Enter` / `=` | `=` | 求值 |
| `Backspace` | `⌫` | 退格 |
| `Esc` / `Delete` / `c` | `C` | 清除 |
| `F9` | `±` | 正负号 |

## 输入处理逻辑

所有输入（无论来自鼠标还是键盘）最终都进入唯一的入口 `pressKey(const QString &key)`，
`key` 就是按钮上的文字（`0`～`9`、`.`、`+`、`−`、`×`、`÷`、`=`、`C`、`⌫`、`±`）：

- 鼠标：20 个按钮的 `clicked` 都连到 `onButtonClicked()`，用 `sender()->text()` 取键值
- 键盘：`keyPressEvent()` 把按键映射成同样的键值后调用 `pressKey()`

计算状态由 4 个成员描述：

| 成员 | 含义 |
| --- | --- |
| `m_operand` | 当前操作数（字符串，便于保留用户输入的原始形态） |
| `m_accumulator` | 左操作数 / 中间结果 |
| `m_pendingOperator` | 待定运算符（`None`/`Add`/`Subtract`/`Multiply`/`Divide`） |
| `m_waitingForOperand` | 是否等待输入新的操作数（按过运算符或等号后为 `true`） |
| `m_error` | 错误状态（除数为 0、结果溢出） |

## 自动化测试

```bat
cd Calculator\tests
mkdir build && cd build
qmake ..\CalculatorTest.pro
mingw32-make -j8
set QT_QPA_PLATFORM=offscreen
.\release\CalculatorTest.exe
```

当前结果：`Totals: 16 passed, 0 failed`（详见 `../测试输出.txt`）。
测试同时用 `QTest::mouseClick`（点击按钮）和 `QTest::keyClicks`（键盘事件）两条路径驱动界面，
其中 `testKeyboardEqualsMouse()` 专门验证两种输入方式结果一致。
