# 实验3 QtSQL 数据库模块与 View/Model 结构的使用

医院诊疗系统用户信息管理（Qt 6 Widgets + SQLite + View/Model）

- 姓名：刘梓敬　学号：2024414290421　班级：软件四班
- 实验日期：2026-11-30
- 源码仓库：https://github.com/zi-67/QtCourse （实验3/HospitalSystem）

## 目录结构

```
实验3/
├── HospitalSystem/                  Qt 工程
│   ├── hospitalsystem.pro / .pri    工程配置（主程序与演示程序共用源文件清单）
│   ├── main.cpp
│   ├── database.h / .cpp            数据库单例：连接、建表、种子数据、操作日志、口令散列
│   ├── mainwindow.h / .cpp          登录页 + 主框架，6 个功能页与增删改查
│   ├── patientdialog.h / .cpp       患者录入与校验
│   ├── doctordialog.h / .cpp        医生录入
│   ├── departmentdialog.h / .cpp    科室录入
│   ├── delegates.h / .cpp           性别列下拉代理
│   ├── apptheme.h                   统一 QSS（白底、细边框）
│   ├── resources.qrc + icons/       程序窗口图标
│   └── tools/shots/                 截图/录屏/验证驱动（不参与正式程序）
├── screenshots/                     27 张运行截图
├── 演示数据/验证日志.txt             每步操作后直接查库得到的核对结果
├── 报告插图/                         报告中裁边缩放后的插图
├── tools/                           报告生成与异常场景抓图脚本
├── 实验3测试视频.mp4 / .zip          连续操作演示（约 46 秒，含字幕）
├── 实验3-QtSQL…_2026秋.docx          任务书模板
└── 实验3-QtSQL…_2026秋-完成.docx     完成稿（28 页）
```

## 编译与运行

```powershell
$env:PATH = "D:\Qt\6.7.2\mingw_64\bin;D:\Qt\Tools\mingw1120_64\bin;" + $env:PATH
cd 实验3\HospitalSystem\build
qmake ..\hospitalsystem.pro
mingw32-make -j8
.\release\HospitalSystem.exe
```

首次启动会在可执行文件所在目录创建 `hospital.db`，自动建表并写入演示数据，无需手工导入 SQL。

演示账号：

| 账号 | 口令 | 角色 |
| --- | --- | --- |
| admin | admin123 | 管理员 |
| wanghaiyan | doctor123 | 医生 |
| chenxiao | nurse123 | 护士 |

可用环境变量 `HOSPITAL_DB_DIR` 指定数据库目录，便于演示“数据库连接失败”的异常场景。

## 功能清单

- 登录：区分“用户名不存在”与“密码错误”，口令以 SHA-256 存库，失败与成功都写操作日志
- 患者管理：QSqlTableModel 列表（id 倒序）、关键字查询（参数化 SQL + 主键回填过滤）、
  新增 / 修改（身份证校验码、手机号、日期、唯一性校验）、删除二次确认、记录数统计与空状态页
- 自定义代理：性别列使用 QComboBox 代理，编辑后立即写库
- 医生管理：QSqlRelationalTableModel 关联科室名称，QSqlRelationalDelegate 提供科室下拉
- 科室管理：有医生归属时禁止删除
- 操作日志：QSqlQueryModel 展示登录与增删改查记录
- 数据查询：QSqlQuery 只读窗口，仅允许 SELECT / WITH / PRAGMA
- 界面切换：外层 QStackedWidget（登录页 / 主框架）+ 内层 QStackedWidget（6 个功能页）
- 开发者信息：登录页与侧边栏显示姓名、学号、班级

## 关于数据库设计方式

任务书建议在 Navicat 中建表。本机没有 Navicat，也没有可用的 MySQL 服务，因此改为
“标准 SQL DDL + SQLite（Qt 自带 QSQLITE 驱动）”建库：字段、主键、外键与约束按任务书 E-R 图设计，
建表语句见 `database.cpp` 的 `createTables()`，运行后可用程序内“数据查询”页执行
`PRAGMA table_info(patients)` 或任意 SELECT 验证结果，效果与在 Navicat 中建表一致。

## 测试

`screenshots/` 为自动化驱动在真实程序中逐步操作得到；每步之后驱动直接查询数据库，
把核对结果写入 `演示数据/验证日志.txt`（登录后 12/6/3 → 新增后 13/6/6 → 删除后 12/6/8 等）。
报告第十一节给出 12 条测试用例，覆盖重复数据、校验码错误、查询无结果、修改后刷新、
自定义代理写库、删除确认、科室删除保护、只读 SQL 保护与数据库连接失败。
