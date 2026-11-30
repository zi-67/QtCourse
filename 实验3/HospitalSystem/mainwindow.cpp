#include "mainwindow.h"

#include "database.h"
#include "delegates.h"
#include "departmentdialog.h"
#include "doctordialog.h"
#include "patientdialog.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QSqlError>
#include <QSqlField>
#include <QSqlQuery>
#include <QSqlRelationalDelegate>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTableView>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

const char *kPageTitles[] = {"患者管理", "医生管理", "科室管理", "操作日志", "数据查询", "关于本系统"};
const char *kPageHints[] = {
    "维护患者档案：查询、新增、修改、删除，双击“性别”单元格可直接用下拉框修改",
    "医生与科室通过 dept_id 关联，科室列由 QSqlRelationalTableModel 关联显示",
    "科室编码与名称唯一；有医生归属的科室不能删除",
    "记录登录、查询与增删改操作，便于追溯数据变更",
    "使用 QSqlQuery / QSqlQueryModel 执行只读 SQL，验证数据一致性",
    "开发者信息、运行环境与数据库概况",
};

void setUpTableView(QTableView *view)
{
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setAlternatingRowColors(true);
    view->setShowGrid(false);
    view->setWordWrap(false);
    view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
                          | QAbstractItemView::EditKeyPressed);
    view->verticalHeader()->setVisible(false);
    view->verticalHeader()->setDefaultSectionSize(34);
    view->horizontalHeader()->setHighlightSections(false);
    view->horizontalHeader()->setStretchLastSection(true);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("医院诊疗信息管理系统 — 刘梓敬 2024414290421"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app_64.png")));
    resize(1280, 820);
    setMinimumSize(1120, 700);

    buildUi();
    openDatabase();
    if (m_dbReady)
        setupModels();
    updateHeader();

    QTimer::singleShot(350, this, &MainWindow::reportDatabaseError);
}

MainWindow::~MainWindow() = default;

// ---------------------------------------------------------------------------
// 界面搭建
// ---------------------------------------------------------------------------
void MainWindow::buildUi()
{
    m_rootStack = new QStackedWidget(this);
    m_rootStack->setObjectName(QStringLiteral("rootStack"));
    setCentralWidget(m_rootStack);

    m_loginPage = createLoginPage();
    m_shellPage = createShellPage();
    m_rootStack->addWidget(m_loginPage);
    m_rootStack->addWidget(m_shellPage);
    m_rootStack->setCurrentWidget(m_loginPage);

    statusBar()->showMessage(QStringLiteral("就绪"));
}

QWidget *MainWindow::createLoginPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("loginPage"));

    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(24, 24, 24, 20);
    outer->addStretch();

    auto *row = new QHBoxLayout;
    row->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setFixedWidth(470);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(40, 34, 40, 26);
    cardLayout->setSpacing(10);

    auto *logo = new QLabel(card);
    logo->setPixmap(QPixmap(QStringLiteral(":/icons/app_64.png")).scaled(
        56, 56, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(logo);

    auto *brand = new QLabel(QStringLiteral("医院诊疗信息管理系统"), card);
    brand->setObjectName(QStringLiteral("brandTitle"));
    brand->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(brand);

    auto *brandSub = new QLabel(QStringLiteral("HOSPITAL INFORMATION MANAGEMENT SYSTEM"), card);
    brandSub->setObjectName(QStringLiteral("brandSub"));
    brandSub->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(brandSub);

    cardLayout->addSpacing(12);

    auto *welcome = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), card);
    welcome->setObjectName(QStringLiteral("welcome"));
    welcome->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(welcome);

    cardLayout->addSpacing(6);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(12);

    m_userEdit = new QLineEdit(card);
    m_userEdit->setObjectName(QStringLiteral("userEdit"));
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userEdit->setText(QStringLiteral("admin"));

    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setObjectName(QStringLiteral("passwordEdit"));
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    form->addRow(QStringLiteral("用户名："), m_userEdit);
    form->addRow(QStringLiteral("密　码："), m_passwordEdit);
    cardLayout->addLayout(form);

    m_loginError = new QLabel(card);
    m_loginError->setObjectName(QStringLiteral("errorLabel"));
    m_loginError->setWordWrap(true);
    m_loginError->setVisible(false);
    cardLayout->addWidget(m_loginError);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    m_loginButton = new QPushButton(QStringLiteral("登 录"), card);
    m_loginButton->setObjectName(QStringLiteral("loginButton"));
    m_loginButton->setProperty("role", QStringLiteral("primary"));
    m_loginButton->setMinimumHeight(38);
    auto *quitButton = new QPushButton(QStringLiteral("退 出"), card);
    quitButton->setObjectName(QStringLiteral("quitButton"));
    quitButton->setMinimumHeight(38);
    buttons->addWidget(quitButton);
    buttons->addWidget(m_loginButton, 1);
    cardLayout->addSpacing(4);
    cardLayout->addLayout(buttons);

    auto *hint = new QLabel(QStringLiteral("演示账号：admin / admin123　　（医生：wanghaiyan / doctor123）"),
                            card);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(hint);

    m_dbStatus = new QLabel(QStringLiteral("● 正在连接数据库…"), card);
    m_dbStatus->setObjectName(QStringLiteral("hintLabel"));
    m_dbStatus->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(m_dbStatus);

    auto *line = new QFrame(card);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet(QStringLiteral("color: #e6edf5;"));
    cardLayout->addWidget(line);

    auto *footer = new QLabel(QStringLiteral("开发者：刘梓敬　学号：2024414290421　软件四班"), card);
    footer->setObjectName(QStringLiteral("devFooter"));
    footer->setAlignment(Qt::AlignHCenter);
    cardLayout->addWidget(footer);

    row->addWidget(card);
    row->addStretch();
    outer->addLayout(row);
    outer->addStretch();

    connect(m_loginButton, &QPushButton::clicked, this, &MainWindow::doLogin);
    connect(quitButton, &QPushButton::clicked, this, &QWidget::close);
    connect(m_userEdit, &QLineEdit::returnPressed, this, &MainWindow::doLogin);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &MainWindow::doLogin);

    return page;
}

QWidget *MainWindow::createShellPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("shellPage"));

    auto *layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // ---- 左侧导航 ----
    auto *sidebar = new QFrame(page);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(218);

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(16, 22, 16, 16);
    sideLayout->setSpacing(6);

    auto *sideTitle = new QLabel(QStringLiteral("医院诊疗系统"), sidebar);
    sideTitle->setObjectName(QStringLiteral("sideTitle"));
    sideLayout->addWidget(sideTitle);

    auto *sideSub = new QLabel(QStringLiteral("HOSPITAL MIS · v1.0"), sidebar);
    sideSub->setObjectName(QStringLiteral("sideSub"));
    sideLayout->addWidget(sideSub);

    sideLayout->addSpacing(14);

    m_nav = new QListWidget(sidebar);
    m_nav->setObjectName(QStringLiteral("nav"));
    m_nav->setIconSize(QSize(20, 20));
    m_nav->setFocusPolicy(Qt::NoFocus);

    struct NavItem { const char *text; const char *icon; };
    const NavItem items[] = {
        {"患者管理", ":/icons/patient.png"},
        {"医生管理", ":/icons/doctor.png"},
        {"科室管理", ":/icons/dept.png"},
        {"操作日志", ":/icons/log.png"},
        {"数据查询", ":/icons/query.png"},
        {"关于本系统", ":/icons/about.png"},
    };
    for (const auto &item : items) {
        auto *listItem = new QListWidgetItem(QIcon(QString::fromLatin1(item.icon)),
                                             QString::fromUtf8(item.text), m_nav);
        listItem->setSizeHint(QSize(0, 44));
    }
    sideLayout->addWidget(m_nav, 1);

    auto *dev = new QLabel(QStringLiteral("开发：刘梓敬\n学号：2024414290421"), sidebar);
    dev->setObjectName(QStringLiteral("sideDev"));
    sideLayout->addWidget(dev);

    auto *logoutButton = new QPushButton(QStringLiteral("退出登录"), sidebar);
    logoutButton->setObjectName(QStringLiteral("logoutButton"));
    logoutButton->setProperty("role", QStringLiteral("ghost"));
    logoutButton->setCursor(Qt::PointingHandCursor);
    sideLayout->addWidget(logoutButton);

    layout->addWidget(sidebar);

    // ---- 右侧内容区 ----
    auto *content = new QWidget(page);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    auto *header = new QFrame(content);
    header->setObjectName(QStringLiteral("headerBar"));
    header->setFixedHeight(66);

    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(20, 8, 20, 8);
    headerLayout->setSpacing(16);

    auto *titleBox = new QVBoxLayout;
    titleBox->setSpacing(2);
    m_pageTitle = new QLabel(QStringLiteral("患者管理"), header);
    m_pageTitle->setObjectName(QStringLiteral("pageTitle"));
    m_pageSub = new QLabel(QString::fromUtf8(kPageHints[0]), header);
    m_pageSub->setObjectName(QStringLiteral("pageSub"));
    titleBox->addWidget(m_pageTitle);
    titleBox->addWidget(m_pageSub);
    headerLayout->addLayout(titleBox);
    headerLayout->addStretch();

    m_userLabel = new QLabel(header);
    m_userLabel->setObjectName(QStringLiteral("userLabel"));
    headerLayout->addWidget(m_userLabel);

    m_dbLabel = new QLabel(QStringLiteral("● 数据库已连接"), header);
    m_dbLabel->setObjectName(QStringLiteral("dbLabel"));
    headerLayout->addWidget(m_dbLabel);

    contentLayout->addWidget(header);

    m_pages = new QStackedWidget(content);
    m_pages->setObjectName(QStringLiteral("pages"));
    m_pages->addWidget(createPatientPage());
    m_pages->addWidget(createDoctorPage());
    m_pages->addWidget(createDepartmentPage());
    m_pages->addWidget(createLogPage());
    m_pages->addWidget(createQueryPage());
    m_pages->addWidget(createAboutPage());
    contentLayout->addWidget(m_pages, 1);

    layout->addWidget(content, 1);

    connect(m_nav, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::doLogout);

    return page;
}

QWidget *MainWindow::createPatientPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 14, 18, 16);
    layout->setSpacing(10);

    // 工具栏完全由代码创建：搜索框、按钮、弹簧与统计标签都通过 addWidget 加入
    m_patientBar = new QToolBar(page);
    m_patientBar->setObjectName(QStringLiteral("patientBar"));
    m_patientBar->setMovable(false);
    m_patientBar->setFloatable(false);
    m_patientBar->setIconSize(QSize(18, 18));
    m_patientBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    auto *searchLabel = new QLabel(QStringLiteral("关键字"), m_patientBar);
    searchLabel->setContentsMargins(0, 0, 2, 0);
    m_patientBar->addWidget(searchLabel);

    m_searchEdit = new QLineEdit(m_patientBar);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 身份证号 / 手机号"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedWidth(230);
    m_patientBar->addWidget(m_searchEdit);

    QAction *searchAction = m_patientBar->addAction(QIcon(QStringLiteral(":/icons/search_dark.png")),
                                                    QStringLiteral("查询"));
    searchAction->setObjectName(QStringLiteral("actSearchPatient"));
    QAction *resetAction = m_patientBar->addAction(QIcon(QStringLiteral(":/icons/reset_dark.png")),
                                                   QStringLiteral("重置"));
    resetAction->setObjectName(QStringLiteral("actResetPatient"));
    m_patientBar->addSeparator();

    QAction *addAction = m_patientBar->addAction(QIcon(QStringLiteral(":/icons/add_dark.png")),
                                                 QStringLiteral("新增患者"));
    addAction->setObjectName(QStringLiteral("actAddPatient"));
    QAction *editAction = m_patientBar->addAction(QIcon(QStringLiteral(":/icons/edit_dark.png")),
                                                  QStringLiteral("修改"));
    editAction->setObjectName(QStringLiteral("actEditPatient"));
    QAction *deleteAction = m_patientBar->addAction(QIcon(QStringLiteral(":/icons/delete_dark.png")),
                                                    QStringLiteral("删除"));
    deleteAction->setObjectName(QStringLiteral("actDeletePatient"));

    auto *spacer = new QWidget(m_patientBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_patientBar->addWidget(spacer);

    m_countLabel = new QLabel(QStringLiteral("共 0 条记录"), m_patientBar);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));
    m_countLabel->setContentsMargins(0, 0, 6, 0);
    m_patientBar->addWidget(m_countLabel);

    layout->addWidget(m_patientBar);

    m_patientStack = new QStackedWidget(page);
    m_patientView = new QTableView(m_patientStack);
    m_patientView->setObjectName(QStringLiteral("patientView"));
    setUpTableView(m_patientView);
    m_patientStack->addWidget(m_patientView);

    auto *emptyPage = new QWidget(m_patientStack);
    auto *emptyLayout = new QVBoxLayout(emptyPage);
    emptyLayout->setContentsMargins(0, 0, 0, 0);
    m_emptyHint = new QLabel(emptyPage);
    m_emptyHint->setObjectName(QStringLiteral("emptyHint"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setText(QStringLiteral("暂无患者记录"));
    emptyLayout->addWidget(m_emptyHint);
    m_patientStack->addWidget(emptyPage);
    m_patientStack->setCurrentIndex(0);

    layout->addWidget(m_patientStack, 1);

    connect(searchAction, &QAction::triggered, this, &MainWindow::onPatientSearch);
    connect(resetAction, &QAction::triggered, this, &MainWindow::resetPatientFilter);
    connect(addAction, &QAction::triggered, this, &MainWindow::addPatient);
    connect(editAction, &QAction::triggered, this, &MainWindow::editPatient);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deletePatient);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onPatientSearch);

    return page;
}

QWidget *MainWindow::createDoctorPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 14, 18, 16);
    layout->setSpacing(10);

    auto *bar = new QToolBar(page);
    bar->setObjectName(QStringLiteral("doctorBar"));
    bar->setMovable(false);
    bar->setIconSize(QSize(18, 18));
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QAction *addAction = bar->addAction(QIcon(QStringLiteral(":/icons/add_dark.png")),
                                        QStringLiteral("新增医生"));
    addAction->setObjectName(QStringLiteral("actAddDoctor"));
    QAction *editAction = bar->addAction(QIcon(QStringLiteral(":/icons/edit_dark.png")),
                                         QStringLiteral("修改"));
    editAction->setObjectName(QStringLiteral("actEditDoctor"));
    QAction *deleteAction = bar->addAction(QIcon(QStringLiteral(":/icons/delete_dark.png")),
                                           QStringLiteral("删除"));
    deleteAction->setObjectName(QStringLiteral("actDeleteDoctor"));
    auto *spacer = new QWidget(bar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);
    auto *hint = new QLabel(QStringLiteral("科室列显示 departments.name（关联模型）"), bar);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setContentsMargins(0, 0, 6, 0);
    bar->addWidget(hint);
    layout->addWidget(bar);

    m_doctorView = new QTableView(page);
    m_doctorView->setObjectName(QStringLiteral("doctorView"));
    setUpTableView(m_doctorView);
    layout->addWidget(m_doctorView, 1);

    connect(addAction, &QAction::triggered, this, &MainWindow::addDoctor);
    connect(editAction, &QAction::triggered, this, &MainWindow::editDoctor);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteDoctor);
    return page;
}

QWidget *MainWindow::createDepartmentPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 14, 18, 16);
    layout->setSpacing(10);

    auto *bar = new QToolBar(page);
    bar->setObjectName(QStringLiteral("departmentBar"));
    bar->setMovable(false);
    bar->setIconSize(QSize(18, 18));
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QAction *addAction = bar->addAction(QIcon(QStringLiteral(":/icons/add_dark.png")),
                                        QStringLiteral("新增科室"));
    addAction->setObjectName(QStringLiteral("actAddDepartment"));
    QAction *editAction = bar->addAction(QIcon(QStringLiteral(":/icons/edit_dark.png")),
                                         QStringLiteral("修改"));
    editAction->setObjectName(QStringLiteral("actEditDepartment"));
    QAction *deleteAction = bar->addAction(QIcon(QStringLiteral(":/icons/delete_dark.png")),
                                           QStringLiteral("删除"));
    deleteAction->setObjectName(QStringLiteral("actDeleteDepartment"));
    auto *spacer = new QWidget(bar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);
    auto *hint = new QLabel(QStringLiteral("有医生归属的科室不能删除（外键约束）"), bar);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setContentsMargins(0, 0, 6, 0);
    bar->addWidget(hint);
    layout->addWidget(bar);

    m_departmentView = new QTableView(page);
    m_departmentView->setObjectName(QStringLiteral("departmentView"));
    setUpTableView(m_departmentView);
    layout->addWidget(m_departmentView, 1);

    connect(addAction, &QAction::triggered, this, &MainWindow::addDepartment);
    connect(editAction, &QAction::triggered, this, &MainWindow::editDepartment);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteDepartment);
    return page;
}

QWidget *MainWindow::createLogPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 14, 18, 16);
    layout->setSpacing(10);

    auto *bar = new QToolBar(page);
    bar->setObjectName(QStringLiteral("logBar"));
    bar->setMovable(false);
    bar->setIconSize(QSize(18, 18));
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QAction *refreshAction = bar->addAction(QIcon(QStringLiteral(":/icons/refresh_dark.png")),
                                            QStringLiteral("刷新"));
    refreshAction->setObjectName(QStringLiteral("actRefreshLogs"));
    auto *spacer = new QWidget(bar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);
    auto *hint = new QLabel(QStringLiteral("按时间倒序显示最近 500 条操作"), bar);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setContentsMargins(0, 0, 6, 0);
    bar->addWidget(hint);
    layout->addWidget(bar);

    m_logView = new QTableView(page);
    m_logView->setObjectName(QStringLiteral("logView"));
    setUpTableView(m_logView);
    m_logView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_logView, 1);

    connect(refreshAction, &QAction::triggered, this, &MainWindow::refreshLogs);
    return page;
}

QWidget *MainWindow::createQueryPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 14, 18, 16);
    layout->setSpacing(10);

    auto *tip = new QLabel(QStringLiteral("只读查询：仅允许 SELECT / WITH / PRAGMA 语句，执行结果显示在下方表格中。"),
                           page);
    tip->setObjectName(QStringLiteral("hintLabel"));
    layout->addWidget(tip);

    m_sqlEdit = new QPlainTextEdit(page);
    m_sqlEdit->setObjectName(QStringLiteral("sqlEdit"));
    m_sqlEdit->setFixedHeight(96);
    m_sqlEdit->setPlainText(QStringLiteral(
        "SELECT id, name, sex, age, mobile, height, weight\n"
        "FROM patients\n"
        "WHERE age >= 60\n"
        "ORDER BY age DESC;"));
    layout->addWidget(m_sqlEdit);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(10);
    auto *execButton = new QPushButton(QStringLiteral("执行查询"), page);
    execButton->setObjectName(QStringLiteral("execQueryButton"));
    execButton->setProperty("role", QStringLiteral("primary"));
    auto *clearButton = new QPushButton(QStringLiteral("清空"), page);
    clearButton->setObjectName(QStringLiteral("clearQueryButton"));
    auto *sampleButton = new QPushButton(QStringLiteral("载入示例"), page);
    sampleButton->setObjectName(QStringLiteral("sampleQueryButton"));
    buttons->addWidget(execButton);
    buttons->addWidget(clearButton);
    buttons->addWidget(sampleButton);
    buttons->addStretch();
    layout->addLayout(buttons);

    m_sqlStatus = new QLabel(QStringLiteral("尚未执行查询"), page);
    m_sqlStatus->setObjectName(QStringLiteral("sqlStatus"));
    m_sqlStatus->setWordWrap(true);
    layout->addWidget(m_sqlStatus);

    m_sqlView = new QTableView(page);
    m_sqlView->setObjectName(QStringLiteral("sqlView"));
    setUpTableView(m_sqlView);
    m_sqlView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_sqlView, 1);

    connect(execButton, &QPushButton::clicked, this, &MainWindow::runSqlQuery);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearSqlEditor);
    connect(sampleButton, &QPushButton::clicked, this, &MainWindow::loadSqlSample);
    return page;
}

QWidget *MainWindow::createAboutPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto *card = new QFrame(page);
    card->setObjectName(QStringLiteral("loginCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(30, 26, 30, 26);
    cardLayout->setSpacing(8);

    auto *title = new QLabel(QStringLiteral("医院诊疗信息管理系统  v1.0"), card);
    title->setObjectName(QStringLiteral("brandTitle"));
    cardLayout->addWidget(title);

    auto *sub = new QLabel(QStringLiteral("Qt Widgets + Qt SQL（SQLite）· MVC 结构 · QStackedWidget 页面切换"), card);
    sub->setObjectName(QStringLiteral("hintLabel"));
    cardLayout->addWidget(sub);

    cardLayout->addSpacing(8);

    auto *developer = new QLabel(QStringLiteral("开发者：刘梓敬　　学号：2024414290421　　班级：软件四班"), card);
    QFont devFont = developer->font();
    devFont.setPointSize(11);
    devFont.setBold(true);
    developer->setFont(devFont);
    cardLayout->addWidget(developer);

    auto *course = new QLabel(QStringLiteral("课程：Qt 应用程序开发（2026 年秋季）　　实验三：QtSQL 数据库模块与 View-Model 结构"), card);
    cardLayout->addWidget(course);

    m_aboutDbPath = new QLabel(card);
    m_aboutDbPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    cardLayout->addWidget(m_aboutDbPath);

    auto *repo = new QLabel(QStringLiteral("源码仓库：https://github.com/zi-67/QtCourse （实验3/HospitalSystem）"), card);
    repo->setTextInteractionFlags(Qt::TextSelectableByMouse);
    cardLayout->addWidget(repo);

    auto *statsTitle = new QLabel(QStringLiteral("数据库概况"), card);
    statsTitle->setObjectName(QStringLiteral("pageTitle"));
    cardLayout->addWidget(statsTitle);

    m_aboutStats = new QLabel(card);
    m_aboutStats->setTextFormat(Qt::PlainText);
    cardLayout->addWidget(m_aboutStats);

    layout->addWidget(card);

    auto *featureCard = new QFrame(page);
    featureCard->setObjectName(QStringLiteral("loginCard"));
    auto *featureLayout = new QVBoxLayout(featureCard);
    featureLayout->setContentsMargins(30, 22, 30, 22);
    featureLayout->setSpacing(6);

    auto *featureTitle = new QLabel(QStringLiteral("功能一览"), featureCard);
    featureTitle->setObjectName(QStringLiteral("pageTitle"));
    featureLayout->addWidget(featureTitle);

    auto *features = new QLabel(QStringLiteral(
        "· 登录检测：SHA-256 加盐口令校验，区分“用户名不存在”“密码错误”与数据库异常\n"
        "· 患者管理：列表显示、关键字查询（QSqlQuery）、新增、修改、删除确认，修改后自动刷新并保持选中行\n"
        "· 数据完整性：身份证 18 位校验码、手机号格式、身份证唯一、必填字段校验、删除二次确认\n"
        "· 医生管理：QSqlRelationalTableModel 关联科室，科室列由 id 显示为名称\n"
        "· 科室管理：编码/名称唯一，存在归属医生时禁止删除\n"
        "· 操作日志：登录、查询与增删改全部落库，按时间倒序查询\n"
        "· 数据查询：QSqlQuery + QSqlQueryModel 执行只读 SQL，用于核对数据一致性"), featureCard);
    features->setWordWrap(true);
    featureLayout->addWidget(features);

    layout->addWidget(featureCard);
    layout->addStretch();

    return page;
}

// ---------------------------------------------------------------------------
// 数据库与模型
// ---------------------------------------------------------------------------
void MainWindow::openDatabase()
{
    QString directory = qEnvironmentVariable("HOSPITAL_DB_DIR");
    if (directory.trimmed().isEmpty())
        directory = QCoreApplication::applicationDirPath();
    m_dbPath = QDir(directory).filePath(QStringLiteral("hospital.db"));

    QString error;
    if (!Database::instance().open(m_dbPath, &error)) {
        m_dbReady = false;
        m_dbError = error;
        m_dbStatus->setObjectName(QStringLiteral("dbStatusBad"));
        m_dbStatus->setText(QStringLiteral("● 数据库未连接，登录功能已禁用"));
        m_dbStatus->style()->unpolish(m_dbStatus);
        m_dbStatus->style()->polish(m_dbStatus);
        if (m_loginButton)
            m_loginButton->setEnabled(false);
        m_dbLabel->setText(QStringLiteral("● 数据库未连接"));
        m_dbLabel->setObjectName(QStringLiteral("dbStatusBad"));
        m_dbLabel->style()->unpolish(m_dbLabel);
        m_dbLabel->style()->polish(m_dbLabel);
        statusBar()->showMessage(QStringLiteral("数据库连接失败：%1").arg(error));
        return;
    }

    m_dbReady = true;
    m_dbStatus->setObjectName(QStringLiteral("dbStatusOk"));
    m_dbStatus->setText(QStringLiteral("● 数据库已连接：hospital.db"));
    m_dbStatus->style()->unpolish(m_dbStatus);
    m_dbStatus->style()->polish(m_dbStatus);
    statusBar()->showMessage(QStringLiteral("数据库已连接：%1").arg(m_dbPath));
}

void MainWindow::reportDatabaseError()
{
    if (m_dbReady || m_dbErrorReported)
        return;
    m_dbErrorReported = true;

    const QString message = QStringLiteral(
                                "无法打开数据库文件：\n%1\n\n错误信息：\n%2\n\n"
                                "已加载的 Qt SQL 驱动：%3\n\n"
                                "请检查：\n"
                                "① 数据目录是否存在，是否具有读写权限；\n"
                                "② Qt 的 sqldrivers 插件（qsqlite.dll）是否随程序部署；\n"
                                "③ 数据库文件是否被其他程序独占。")
                                .arg(m_dbPath, m_dbError, Database::drivers().join(QStringLiteral(", ")));
    QMessageBox box(QMessageBox::Critical, QStringLiteral("数据库连接失败"), message,
                    QMessageBox::Ok, this);
    box.setObjectName(QStringLiteral("dbErrorBox"));
    box.exec();
}

void MainWindow::setupModels()
{
    configurePatientModel();
    configureDoctorModel();
    configureDepartmentModel();

    m_logModel = new QSqlQueryModel(this);
    m_logView->setModel(m_logModel);

    m_sqlModel = new QSqlQueryModel(this);
    m_sqlView->setModel(m_sqlModel);

    updatePatientCount();
    updatePatientEmptyState();
    updateAboutStatistics();
    m_aboutDbPath->setText(QStringLiteral("数据库文件：") + QDir::toNativeSeparators(m_dbPath));
}

void MainWindow::configurePatientModel()
{
    m_patientModel = new QSqlTableModel(this, Database::instance().db());
    m_patientModel->setTable(QStringLiteral("patients"));
    m_patientModel->setEditStrategy(QSqlTableModel::OnFieldChange);
    m_patientModel->setSort(m_patientModel->fieldIndex(QStringLiteral("id")), Qt::DescendingOrder);
    m_patientModel->select();

    const auto setHeader = [this](const char *field, const QString &text) {
        const int column = m_patientModel->fieldIndex(QString::fromLatin1(field));
        if (column >= 0)
            m_patientModel->setHeaderData(column, Qt::Horizontal, text);
    };
    setHeader("id", QStringLiteral("ID"));
    setHeader("id_card", QStringLiteral("身份证号"));
    setHeader("name", QStringLiteral("姓名"));
    setHeader("sex", QStringLiteral("性别"));
    setHeader("dob", QStringLiteral("出生日期"));
    setHeader("height", QStringLiteral("身高(cm)"));
    setHeader("weight", QStringLiteral("体重(kg)"));
    setHeader("mobile", QStringLiteral("手机号"));
    setHeader("age", QStringLiteral("年龄"));
    setHeader("created_at", QStringLiteral("登记时间"));

    m_patientView->setModel(m_patientModel);
    m_patientView->setSortingEnabled(true);
    m_patientView->setItemDelegateForColumn(m_patientModel->fieldIndex(QStringLiteral("sex")),
                                            new SexDelegate(this));

    const QList<int> widths = {52, 168, 82, 56, 100, 82, 82, 118, 52, 148};
    for (int column = 0; column < widths.size() && column < m_patientModel->columnCount(); ++column)
        m_patientView->setColumnWidth(column, widths.at(column));
}

void MainWindow::configureDoctorModel()
{
    m_doctorModel = new QSqlRelationalTableModel(this, Database::instance().db());
    m_doctorModel->setTable(QStringLiteral("doctors"));
    m_doctorModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_doctorModel->setRelation(m_doctorModel->fieldIndex(QStringLiteral("dept_id")),
                               QSqlRelation(QStringLiteral("departments"), QStringLiteral("id"),
                                            QStringLiteral("name")));
    m_doctorModel->setJoinMode(QSqlRelationalTableModel::LeftJoin);
    m_doctorModel->select();

    const auto setHeader = [this](const char *field, const QString &text) {
        const int column = m_doctorModel->fieldIndex(QString::fromLatin1(field));
        if (column >= 0)
            m_doctorModel->setHeaderData(column, Qt::Horizontal, text);
    };
    setHeader("id", QStringLiteral("ID"));
    setHeader("emp_no", QStringLiteral("工号"));
    setHeader("name", QStringLiteral("姓名"));
    setHeader("dept_id", QStringLiteral("科室"));
    setHeader("title", QStringLiteral("职称"));
    setHeader("phone", QStringLiteral("电话"));

    m_doctorView->setModel(m_doctorModel);
    m_doctorView->setItemDelegate(new QSqlRelationalDelegate(m_doctorView));
    m_doctorView->setColumnHidden(m_doctorModel->fieldIndex(QStringLiteral("id")), true);
    m_doctorView->setColumnWidth(m_doctorModel->fieldIndex(QStringLiteral("emp_no")), 100);
    m_doctorView->setColumnWidth(m_doctorModel->fieldIndex(QStringLiteral("name")), 120);
    m_doctorView->setColumnWidth(m_doctorModel->fieldIndex(QStringLiteral("dept_id")), 140);
    m_doctorView->setColumnWidth(m_doctorModel->fieldIndex(QStringLiteral("title")), 160);
}

void MainWindow::configureDepartmentModel()
{
    m_departmentModel = new QSqlTableModel(this, Database::instance().db());
    m_departmentModel->setTable(QStringLiteral("departments"));
    m_departmentModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_departmentModel->select();

    const auto setHeader = [this](const char *field, const QString &text) {
        const int column = m_departmentModel->fieldIndex(QString::fromLatin1(field));
        if (column >= 0)
            m_departmentModel->setHeaderData(column, Qt::Horizontal, text);
    };
    setHeader("id", QStringLiteral("ID"));
    setHeader("code", QStringLiteral("编码"));
    setHeader("name", QStringLiteral("科室名称"));
    setHeader("location", QStringLiteral("位置"));
    setHeader("phone", QStringLiteral("电话"));

    m_departmentView->setModel(m_departmentModel);
    m_departmentView->setColumnHidden(m_departmentModel->fieldIndex(QStringLiteral("id")), true);
    m_departmentView->setColumnWidth(m_departmentModel->fieldIndex(QStringLiteral("code")), 110);
    m_departmentView->setColumnWidth(m_departmentModel->fieldIndex(QStringLiteral("name")), 180);
    m_departmentView->setColumnWidth(m_departmentModel->fieldIndex(QStringLiteral("location")), 220);
}

// ---------------------------------------------------------------------------
// 登录与页面切换
// ---------------------------------------------------------------------------
void MainWindow::doLogin()
{
    QString message;
    login(m_userEdit->text(), m_passwordEdit->text(), &message);
}

bool MainWindow::login(const QString &username, const QString &password, QString *message)
{
    const auto fail = [this, message](const QString &text) {
        showLoginError(text);
        if (message)
            *message = text;
        return false;
    };

    if (!m_dbReady)
        return fail(QStringLiteral("数据库未连接，无法登录。请先解决数据库连接问题。"));

    const QString user = username.trimmed();
    if (user.isEmpty() || password.isEmpty())
        return fail(QStringLiteral("请输入用户名和密码。"));

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT fullname, password, role FROM users WHERE username = ?"));
    query.addBindValue(user);
    if (!query.exec())
        return fail(QStringLiteral("查询用户失败：%1").arg(query.lastError().text()));

    if (!query.next()) {
        Database::instance().log(user, QStringLiteral("登录失败"), QStringLiteral("用户名不存在"));
        return fail(QStringLiteral("用户名不存在，请确认后重试。"));
    }

    const QString stored = query.value(QStringLiteral("password")).toString();
    const QString fullname = query.value(QStringLiteral("fullname")).toString();
    const QString role = query.value(QStringLiteral("role")).toString();

    if (Database::hashPassword(password) != stored) {
        Database::instance().log(user, QStringLiteral("登录失败"), QStringLiteral("密码错误"));
        return fail(QStringLiteral("密码错误，请重新输入。"));
    }

    m_currentUser = user;
    m_currentName = fullname;
    m_currentRole = role;
    Database::instance().log(user, QStringLiteral("登录成功"), role);

    m_loginError->setVisible(false);
    m_passwordEdit->clear();
    m_rootStack->setCurrentWidget(m_shellPage);
    m_nav->setCurrentRow(0);
    m_pages->setCurrentIndex(0);
    updateHeader();
    refreshAll();

    statusBar()->showMessage(QStringLiteral("欢迎，%1（%2）。数据库：%3")
                                 .arg(fullname, role, QDir::toNativeSeparators(m_dbPath)),
                             8000);
    return true;
}

void MainWindow::doLogout()
{
    if (!m_currentUser.isEmpty())
        Database::instance().log(m_currentUser, QStringLiteral("退出登录"), m_currentRole);
    m_currentUser.clear();
    m_currentName.clear();
    m_currentRole.clear();
    m_passwordEdit->clear();
    m_userEdit->setText(QStringLiteral("admin"));
    m_loginError->setVisible(false);
    m_rootStack->setCurrentWidget(m_loginPage);
    m_userLabel->setText(QStringLiteral("未登录"));
    m_searchEdit->clear();
    if (m_patientModel) {
        m_patientModel->setFilter(QString());
        m_patientModel->select();
        updatePatientCount();
        updatePatientEmptyState();
    }
    statusBar()->showMessage(QStringLiteral("已退出登录"), 5000);
}

void MainWindow::showLoginError(const QString &text)
{
    m_loginError->setText(QStringLiteral("⚠ ") + text);
    m_loginError->setVisible(true);
}

void MainWindow::updateHeader()
{
    if (m_currentUser.isEmpty()) {
        m_userLabel->setText(QStringLiteral("未登录"));
    } else {
        m_userLabel->setText(QStringLiteral("当前用户：%1（%2）").arg(m_currentName, m_currentRole));
    }
    m_dbLabel->setText(m_dbReady ? QStringLiteral("● 数据库已连接")
                                 : QStringLiteral("● 数据库未连接"));
}

void MainWindow::showPage(int index)
{
    if (index < 0 || index >= m_pages->count())
        return;
    m_nav->setCurrentRow(index);
    m_pages->setCurrentIndex(index);
}

int MainWindow::currentPage() const
{
    return m_pages->currentIndex();
}

void MainWindow::onNavChanged(int row)
{
    if (row < 0)
        return;
    m_pages->setCurrentIndex(row);
    m_pageTitle->setText(QString::fromUtf8(kPageTitles[row]));
    m_pageSub->setText(QString::fromUtf8(kPageHints[row]));

    if (row == 3)
        refreshLogs();
    else if (row == 4 && m_sqlEdit && m_sqlEdit->toPlainText().trimmed().isEmpty())
        loadSqlSample();
    else if (row == 5)
        updateAboutStatistics();
}

// ---------------------------------------------------------------------------
// 患者：查询 / 新增 / 修改 / 删除
// ---------------------------------------------------------------------------
void MainWindow::onPatientSearch()
{
    QString message;
    searchPatients(&message);
}

bool MainWindow::searchPatients(QString *message)
{
    if (!ensureDatabase() || !m_patientModel)
        return false;

    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        resetPatientFilter();
        if (message)
            *message = QStringLiteral("请输入查询关键字");
        return false;
    }

    QString escaped = keyword;
    escaped.replace(QStringLiteral("\\"), QStringLiteral("\\\\"));
    escaped.replace(QStringLiteral("%"), QStringLiteral("\\%"));
    escaped.replace(QStringLiteral("_"), QStringLiteral("\\_"));
    const QString like = QStringLiteral("%") + escaped + QStringLiteral("%");

    // 用 QSqlQuery 做参数化查询，先取出命中的主键，再交给 QSqlTableModel 过滤显示，
    // 这样视图仍然可编辑，也不会把用户输入直接拼进 SQL。
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT id FROM patients"
        " WHERE name LIKE ? ESCAPE '\\'"
        "    OR id_card LIKE ? ESCAPE '\\'"
        "    OR mobile LIKE ? ESCAPE '\\'"
        " ORDER BY id DESC"));
    for (int i = 0; i < 3; ++i)
        query.addBindValue(like);
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             QStringLiteral("执行查询时出错：\n%1")
                                 .arg(friendlyError(query.lastError().text())));
        return false;
    }

    QStringList ids;
    while (query.next())
        ids << query.value(0).toString();

    if (ids.isEmpty()) {
        m_patientModel->setFilter(QStringLiteral("1 = 0"));
        m_patientModel->select();
        updatePatientCount();
        updatePatientEmptyState();
        m_countLabel->setText(QStringLiteral("筛选结果 0 条"));
        Database::instance().log(m_currentUser, QStringLiteral("查询患者"),
                                 QStringLiteral("关键字“%1”，无结果").arg(keyword));
        statusBar()->showMessage(QStringLiteral("查询“%1”：未找到匹配记录").arg(keyword), 8000);
        if (message)
            *message = QStringLiteral("未找到匹配记录");
        return false;
    }

    m_patientModel->setFilter(QStringLiteral("id IN (%1)").arg(ids.join(QLatin1Char(','))));
    m_patientModel->select();
    updatePatientCount();
    m_patientStack->setCurrentIndex(0);
    m_countLabel->setText(QStringLiteral("筛选结果 %1 条").arg(m_patientModel->rowCount()));
    Database::instance().log(m_currentUser, QStringLiteral("查询患者"),
                             QStringLiteral("关键字“%1”，命中 %2 条").arg(keyword).arg(ids.size()));
    statusBar()->showMessage(QStringLiteral("查询“%1”：命中 %2 条记录").arg(keyword).arg(ids.size()),
                             8000);
    if (message)
        *message = QStringLiteral("命中 %1 条记录").arg(ids.size());
    return true;
}

void MainWindow::resetPatientFilter()
{
    if (!m_patientModel)
        return;
    m_searchEdit->clear();
    m_patientModel->setFilter(QString());
    m_patientModel->select();
    updatePatientCount();
    updatePatientEmptyState();
    m_patientStack->setCurrentIndex(m_patientModel->rowCount() > 0 ? 0 : 1);
    m_countLabel->setText(QStringLiteral("共 %1 条记录").arg(m_patientModel->rowCount()));
    statusBar()->showMessage(QStringLiteral("已恢复完整患者列表（%1 条）")
                                 .arg(m_patientModel->rowCount()),
                             6000);
}

void MainWindow::setSearchKeyword(const QString &keyword)
{
    m_searchEdit->setText(keyword);
}

void MainWindow::addPatient()
{
    if (!ensureDatabase() || !m_patientModel)
        return;

    PatientDialog dialog(PatientDialog::Add, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QSqlRecord record = dialog.patientRecord();
    QSqlRecord insertRecord = record;
    QSqlField createdField(QStringLiteral("created_at"), QMetaType(QMetaType::QString));
    createdField.setValue(QDateTime::currentDateTime().toString(
        QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    insertRecord.append(createdField);

    const int row = m_patientModel->rowCount();
    bool ok = m_patientModel->insertRecord(row, insertRecord);
    QString error;
    if (!ok)
        error = m_patientModel->lastError().text();
    if (ok && !m_patientModel->submitAll()) {
        ok = false;
        error = m_patientModel->lastError().text();
    }

    if (!ok) {
        m_patientModel->revertAll();
        m_patientModel->select();
        QMessageBox::warning(this, QStringLiteral("新增失败"),
                             QStringLiteral("患者信息未写入数据库：\n%1").arg(friendlyError(error)));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("新增患者"),
                             QStringLiteral("%1 / %2").arg(dialog.patientName(), dialog.idCard()));

    m_searchEdit->clear();
    m_patientModel->setFilter(QString());
    m_patientModel->select();
    updatePatientCount();
    updatePatientEmptyState();
    selectPatientRow(dialog.idCard());
    statusBar()->showMessage(QStringLiteral("已新增患者“%1”，当前共 %2 条记录")
                                 .arg(dialog.patientName())
                                 .arg(m_patientModel->rowCount()),
                             8000);
    emit patientDataChanged();
}

void MainWindow::editPatient()
{
    if (!ensureDatabase() || !m_patientModel)
        return;

    const int row = currentRowOf(m_patientView);
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在患者列表中选择要修改的记录。"));
        return;
    }

    const QSqlRecord current = m_patientModel->record(row);
    PatientDialog dialog(PatientDialog::Edit, this);
    dialog.setPatient(current);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QSqlRecord values = dialog.patientRecord();
    QString failedField;
    QString error;
    bool ok = true;
    for (int i = 0; i < values.count(); ++i) {
        const QString field = values.fieldName(i);
        const int column = m_patientModel->fieldIndex(field);
        if (column < 0)
            continue;
        if (!m_patientModel->setData(m_patientModel->index(row, column), values.value(i))) {
            ok = false;
            failedField = field;
            error = m_patientModel->lastError().text();
            break;
        }
    }
    if (ok && !m_patientModel->submitAll()) {
        ok = false;
        error = m_patientModel->lastError().text();
    }

    if (!ok) {
        m_patientModel->revertAll();
        m_patientModel->select();
        QMessageBox::warning(this, QStringLiteral("修改失败"),
                             QStringLiteral("字段“%1”更新失败：\n%2")
                                 .arg(failedField, friendlyError(error)));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("修改患者"),
                             QStringLiteral("%1 / %2").arg(dialog.patientName(), dialog.idCard()));

    const QString card = dialog.idCard();
    m_patientModel->select();
    updatePatientCount();
    selectPatientRow(card);
    statusBar()->showMessage(QStringLiteral("已保存患者“%1”的修改，表格已刷新")
                                 .arg(dialog.patientName()),
                             8000);
    emit patientDataChanged();
}

void MainWindow::deletePatient()
{
    if (!ensureDatabase() || !m_patientModel)
        return;

    const int row = currentRowOf(m_patientView);
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在患者列表中选择要删除的记录。"));
        return;
    }

    const QSqlRecord record = m_patientModel->record(row);
    const QString name = record.value(QStringLiteral("name")).toString();
    const QString card = record.value(QStringLiteral("id_card")).toString();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定删除患者“%1”吗？\n身份证号：%2\n\n删除后该记录不可恢复。")
            .arg(name, card),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    bool ok = m_patientModel->removeRow(row);
    QString error;
    if (!ok)
        error = m_patientModel->lastError().text();
    if (ok && !m_patientModel->submitAll()) {
        ok = false;
        error = m_patientModel->lastError().text();
    }

    if (!ok) {
        m_patientModel->revertAll();
        m_patientModel->select();
        QMessageBox::warning(this, QStringLiteral("删除失败"),
                             QStringLiteral("记录未能删除：\n%1").arg(friendlyError(error)));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("删除患者"),
                             QStringLiteral("%1 / %2").arg(name, card));

    m_patientModel->select();
    updatePatientCount();
    updatePatientEmptyState();
    statusBar()->showMessage(QStringLiteral("已删除患者“%1”，当前共 %2 条记录")
                                 .arg(name)
                                 .arg(m_patientModel->rowCount()),
                             8000);
    emit patientDataChanged();
}

int MainWindow::currentRowOf(QTableView *view) const
{
    if (!view || !view->model())
        return -1;
    const QModelIndex index = view->currentIndex();
    if (!index.isValid())
        return -1;
    return index.row();
}

void MainWindow::selectRowByField(QTableView *view, const QString &field, const QVariant &value)
{
    if (!view || !view->model())
        return;
    auto *model = view->model();
    int column = -1;
    for (int i = 0; i < model->columnCount(); ++i) {
        if (model->headerData(i, Qt::Horizontal).toString() == field) {
            column = i;
            break;
        }
    }
    if (column < 0)
        return;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->index(row, column).data().toString() == value.toString()) {
            view->selectRow(row);
            view->scrollTo(model->index(row, 0));
            return;
        }
    }
}

void MainWindow::selectPatientRow(const QString &idCard)
{
    selectRowByField(m_patientView, QStringLiteral("身份证号"), idCard);
}

int MainWindow::patientCount() const
{
    return m_patientModel ? m_patientModel->rowCount() : 0;
}

void MainWindow::updatePatientCount()
{
    if (!m_patientModel)
        return;
    while (m_patientModel->canFetchMore())
        m_patientModel->fetchMore();
    const QString filter = m_patientModel->filter();
    if (!filter.isEmpty() && filter != QStringLiteral("1 = 0"))
        m_countLabel->setText(QStringLiteral("筛选结果 %1 条").arg(m_patientModel->rowCount()));
    else
        m_countLabel->setText(QStringLiteral("共 %1 条记录").arg(m_patientModel->rowCount()));
}

void MainWindow::updatePatientEmptyState()
{
    if (!m_patientModel || !m_patientStack)
        return;
    if (m_patientModel->rowCount() > 0) {
        m_patientStack->setCurrentIndex(0);
        return;
    }

    if (!m_patientModel->filter().isEmpty() && m_patientModel->filter() != QStringLiteral("1 = 0")) {
        m_emptyHint->setText(QStringLiteral("没有符合条件的患者记录\n请更换关键字，或点击“重置”恢复完整列表"));
    } else if (!m_searchEdit->text().trimmed().isEmpty()) {
        m_emptyHint->setText(QStringLiteral("未找到与“%1”匹配的记录\n请更换关键字，或点击“重置”恢复完整列表")
                                 .arg(m_searchEdit->text().trimmed()));
    } else {
        m_emptyHint->setText(QStringLiteral("暂无患者记录\n点击“新增患者”登记第一条记录"));
    }
    m_patientStack->setCurrentIndex(1);
}

// ---------------------------------------------------------------------------
// 医生管理
// ---------------------------------------------------------------------------
void MainWindow::addDoctor()
{
    if (!ensureDatabase())
        return;
    DoctorDialog dialog(DoctorDialog::Add, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO doctors(emp_no, name, dept_id, title, phone) VALUES(?,?,?,?,?)"));
    query.addBindValue(dialog.empNo());
    query.addBindValue(dialog.doctorName());
    query.addBindValue(dialog.departmentId());
    query.addBindValue(dialog.title());
    query.addBindValue(dialog.phone());
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("新增医生失败"),
                             friendlyError(query.lastError().text()));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("新增医生"),
                             QStringLiteral("%1 / %2").arg(dialog.doctorName(), dialog.empNo()));
    m_doctorModel->select();
    selectRowByField(m_doctorView, QStringLiteral("工号"), dialog.empNo());
    statusBar()->showMessage(QStringLiteral("已新增医生“%1”，医生总数 %2")
                                 .arg(dialog.doctorName())
                                 .arg(m_doctorModel->rowCount()),
                             6000);
}

void MainWindow::editDoctor()
{
    if (!ensureDatabase())
        return;
    const int row = currentRowOf(m_doctorView);
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在医生列表中选择要修改的记录。"));
        return;
    }

    const QSqlRecord record = m_doctorModel->record(row);
    DoctorDialog dialog(DoctorDialog::Edit, this);
    dialog.loadDepartments();
    dialog.setDoctor(record);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE doctors SET emp_no = ?, name = ?, dept_id = ?, title = ?, phone = ? WHERE id = ?"));
    query.addBindValue(dialog.empNo());
    query.addBindValue(dialog.doctorName());
    query.addBindValue(dialog.departmentId());
    query.addBindValue(dialog.title());
    query.addBindValue(dialog.phone());
    query.addBindValue(record.value(QStringLiteral("id")));
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("修改医生失败"),
                             friendlyError(query.lastError().text()));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("修改医生"),
                             QStringLiteral("%1 / %2").arg(dialog.doctorName(), dialog.empNo()));
    m_doctorModel->select();
    selectRowByField(m_doctorView, QStringLiteral("工号"), dialog.empNo());
    statusBar()->showMessage(QStringLiteral("已保存医生“%1”的修改").arg(dialog.doctorName()), 6000);
}

void MainWindow::deleteDoctor()
{
    if (!ensureDatabase())
        return;
    const int row = currentRowOf(m_doctorView);
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在医生列表中选择要删除的记录。"));
        return;
    }

    const QSqlRecord record = m_doctorModel->record(row);
    const QString name = record.value(QStringLiteral("name")).toString();
    const QString empNo = record.value(QStringLiteral("emp_no")).toString();
    const auto answer = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定删除医生“%1”（工号 %2）吗？").arg(name, empNo),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("DELETE FROM doctors WHERE id = ?"));
    query.addBindValue(record.value(QStringLiteral("id")));
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("删除医生失败"),
                             friendlyError(query.lastError().text()));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("删除医生"),
                             QStringLiteral("%1 / %2").arg(name, empNo));
    m_doctorModel->select();
    statusBar()->showMessage(QStringLiteral("已删除医生“%1”").arg(name), 6000);
}

// ---------------------------------------------------------------------------
// 科室管理
// ---------------------------------------------------------------------------
void MainWindow::addDepartment()
{
    if (!ensureDatabase())
        return;
    DepartmentDialog dialog(DepartmentDialog::Add, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO departments(code, name, location, phone) VALUES(?,?,?,?)"));
    query.addBindValue(dialog.code());
    query.addBindValue(dialog.departmentName());
    query.addBindValue(dialog.location());
    query.addBindValue(dialog.phone());
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("新增科室失败"),
                             friendlyError(query.lastError().text()));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("新增科室"),
                             QStringLiteral("%1 / %2").arg(dialog.departmentName(), dialog.code()));
    m_departmentModel->select();
    selectRowByField(m_departmentView, QStringLiteral("编码"), dialog.code());
    statusBar()->showMessage(QStringLiteral("已新增科室“%1”").arg(dialog.departmentName()), 6000);
}

void MainWindow::editDepartment()
{
    if (!ensureDatabase())
        return;
    const int row = currentRowOf(m_departmentView);
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在科室列表中选择要修改的记录。"));
        return;
    }

    const QSqlRecord record = m_departmentModel->record(row);
    DepartmentDialog dialog(DepartmentDialog::Edit, this);
    dialog.setDepartment(record);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE departments SET code = ?, name = ?, location = ?, phone = ? WHERE id = ?"));
    query.addBindValue(dialog.code());
    query.addBindValue(dialog.departmentName());
    query.addBindValue(dialog.location());
    query.addBindValue(dialog.phone());
    query.addBindValue(record.value(QStringLiteral("id")));
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("修改科室失败"),
                             friendlyError(query.lastError().text()));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("修改科室"),
                             QStringLiteral("%1 / %2").arg(dialog.departmentName(), dialog.code()));
    m_departmentModel->select();
    m_doctorModel->select();
    selectRowByField(m_departmentView, QStringLiteral("编码"), dialog.code());
    statusBar()->showMessage(QStringLiteral("已保存科室“%1”的修改").arg(dialog.departmentName()), 6000);
}

void MainWindow::deleteDepartment()
{
    if (!ensureDatabase())
        return;
    const int row = currentRowOf(m_departmentView);
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在科室列表中选择要删除的记录。"));
        return;
    }

    const QSqlRecord record = m_departmentModel->record(row);
    const QString name = record.value(QStringLiteral("name")).toString();
    const QVariant id = record.value(QStringLiteral("id"));

    QSqlQuery countQuery(Database::instance().db());
    countQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM doctors WHERE dept_id = ?"));
    countQuery.addBindValue(id);
    int doctorCount = 0;
    if (countQuery.exec() && countQuery.next())
        doctorCount = countQuery.value(0).toInt();
    if (doctorCount > 0) {
        QMessageBox::warning(this, QStringLiteral("无法删除"),
                             QStringLiteral("科室“%1”下仍有 %2 名医生，请先在“医生管理”中调整其所属科室。")
                                 .arg(name)
                                 .arg(doctorCount));
        return;
    }

    if (QMessageBox::question(this, QStringLiteral("删除确认"),
                              QStringLiteral("确定删除科室“%1”吗？").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("DELETE FROM departments WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("删除科室失败"),
                             friendlyError(query.lastError().text()));
        return;
    }

    Database::instance().log(m_currentUser, QStringLiteral("删除科室"), name);
    m_departmentModel->select();
    statusBar()->showMessage(QStringLiteral("已删除科室“%1”").arg(name), 6000);
}

// ---------------------------------------------------------------------------
// 操作日志与 SQL 查询
// ---------------------------------------------------------------------------
void MainWindow::refreshAll()
{
    if (!m_dbReady)
        return;
    if (m_patientModel) {
        m_patientModel->select();
        updatePatientCount();
        updatePatientEmptyState();
    }
    if (m_doctorModel)
        m_doctorModel->select();
    if (m_departmentModel)
        m_departmentModel->select();
    refreshLogs();
    updateAboutStatistics();
}

void MainWindow::refreshLogs()
{
    if (!m_dbReady || !m_logModel)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT created_at AS 时间, username AS 用户, event AS 事件, detail AS 详情"
        " FROM logs ORDER BY id DESC LIMIT 500"));
    if (!query.exec()) {
        statusBar()->showMessage(QStringLiteral("读取操作日志失败：%1").arg(query.lastError().text()),
                                 8000);
        return;
    }
    m_logModel->setQuery(std::move(query));
    if (m_logModel->lastError().isValid()) {
        statusBar()->showMessage(QStringLiteral("读取操作日志失败：%1")
                                     .arg(m_logModel->lastError().text()),
                                 8000);
        return;
    }
    for (int column = 0; column < m_logModel->columnCount(); ++column) {
        const QString header = m_logModel->record().fieldName(column);
        m_logModel->setHeaderData(column, Qt::Horizontal, header);
    }
    m_logView->setColumnWidth(0, 160);
    m_logView->setColumnWidth(1, 120);
    m_logView->setColumnWidth(2, 120);
}

void MainWindow::runSqlQuery()
{
    if (!ensureDatabase())
        return;

    const QString sql = m_sqlEdit->toPlainText().trimmed();
    if (sql.isEmpty()) {
        setSqlStatus(QStringLiteral("请输入 SQL 语句。"), true);
        return;
    }

    const QString lower = sql.toLower();
    if (!(lower.startsWith(QStringLiteral("select")) || lower.startsWith(QStringLiteral("with"))
          || lower.startsWith(QStringLiteral("pragma")))) {
        setSqlStatus(QStringLiteral("为保护数据，本页只允许 SELECT / WITH / PRAGMA 只读查询。"), true);
        return;
    }

    QElapsedTimer timer;
    timer.start();
    QSqlQuery query(Database::instance().db());
    if (!query.exec(sql)) {
        setSqlStatus(QStringLiteral("SQL 执行失败：%1").arg(query.lastError().text()), true);
        return;
    }

    m_sqlModel->setQuery(std::move(query));
    if (m_sqlModel->lastError().isValid()) {
        setSqlStatus(QStringLiteral("读取结果集失败：%1").arg(m_sqlModel->lastError().text()), true);
        return;
    }
    for (int column = 0; column < m_sqlModel->columnCount(); ++column) {
        const QString header = m_sqlModel->record().fieldName(column);
        m_sqlModel->setHeaderData(column, Qt::Horizontal, header);
    }
    if (m_sqlModel->rowCount() == 0) {
        setSqlStatus(QStringLiteral("查询成功，但结果集为空（0 行），耗时 %1 ms").arg(timer.elapsed()),
                     false);
    } else {
        setSqlStatus(QStringLiteral("查询成功：返回 %1 行，耗时 %2 ms")
                         .arg(m_sqlModel->rowCount())
                         .arg(timer.elapsed()),
                     false);
    }
    statusBar()->showMessage(QStringLiteral("SQL 查询完成，返回 %1 行").arg(m_sqlModel->rowCount()),
                             6000);
}

void MainWindow::clearSqlEditor()
{
    m_sqlEdit->clear();
    m_sqlModel->clear();
    setSqlStatus(QStringLiteral("已清空 SQL 与结果集。"), false);
}

void MainWindow::loadSqlSample()
{
    m_sqlEdit->setPlainText(QStringLiteral(
        "SELECT d.name AS 科室, COUNT(doc.id) AS 医生数\n"
        "FROM departments d\n"
        "LEFT JOIN doctors doc ON doc.dept_id = d.id\n"
        "GROUP BY d.id\n"
        "ORDER BY 医生数 DESC;"));
    setSqlStatus(QStringLiteral("已载入示例：按科室统计医生人数。"), false);
}

void MainWindow::setSqlStatus(const QString &text, bool error)
{
    m_sqlStatus->setText(text);
    m_sqlStatus->setObjectName(error ? QStringLiteral("sqlStatusError")
                                     : QStringLiteral("sqlStatus"));
    m_sqlStatus->style()->unpolish(m_sqlStatus);
    m_sqlStatus->style()->polish(m_sqlStatus);
}

// ---------------------------------------------------------------------------
// 辅助
// ---------------------------------------------------------------------------
void MainWindow::updateAboutStatistics()
{
    if (!m_dbReady || !m_aboutStats)
        return;
    QSqlQuery query(Database::instance().db());
    if (!query.exec(QStringLiteral(
            "SELECT (SELECT COUNT(*) FROM users), (SELECT COUNT(*) FROM patients),"
            "       (SELECT COUNT(*) FROM doctors), (SELECT COUNT(*) FROM departments),"
            "       (SELECT COUNT(*) FROM logs)"))
        || !query.next()) {
        m_aboutStats->setText(QStringLiteral("数据库统计失败：%1").arg(query.lastError().text()));
        return;
    }
    m_aboutStats->setText(QStringLiteral(
                              "用户 %1 条　患者 %2 条　医生 %3 条　科室 %4 条　操作日志 %5 条")
                              .arg(query.value(0).toInt())
                              .arg(query.value(1).toInt())
                              .arg(query.value(2).toInt())
                              .arg(query.value(3).toInt())
                              .arg(query.value(4).toInt()));
    if (m_aboutDbPath && m_aboutDbPath->text().isEmpty())
        m_aboutDbPath->setText(QStringLiteral("数据库文件：") + QDir::toNativeSeparators(m_dbPath));
}

void MainWindow::logEvent(const QString &event, const QString &detail)
{
    Database::instance().log(m_currentUser, event, detail);
}

QString MainWindow::friendlyError(const QString &raw) const
{
    if (raw.contains(QStringLiteral("UNIQUE constraint failed: patients.id_card")))
        return QStringLiteral("身份证号已存在（数据库唯一约束拒绝写入）。");
    if (raw.contains(QStringLiteral("UNIQUE constraint failed: doctors.emp_no")))
        return QStringLiteral("医生工号已存在（数据库唯一约束拒绝写入）。");
    if (raw.contains(QStringLiteral("UNIQUE constraint failed: departments")))
        return QStringLiteral("科室编码或名称已存在（数据库唯一约束拒绝写入）。");
    if (raw.contains(QStringLiteral("CHECK constraint failed")))
        return QStringLiteral("字段取值不符合数据库约束（例如性别只能是“男”或“女”）。");
    if (raw.contains(QStringLiteral("FOREIGN KEY constraint failed")))
        return QStringLiteral("存在关联数据，操作被外键约束拒绝。");
    if (raw.contains(QStringLiteral("database is locked")))
        return QStringLiteral("数据库被其他程序占用，请关闭后重试。");
    if (raw.contains(QStringLiteral("readonly")))
        return QStringLiteral("数据库文件为只读，无法写入。");
    return raw;
}

bool MainWindow::ensureDatabase()
{
    if (m_dbReady)
        return true;
    QMessageBox::warning(this, QStringLiteral("数据库未连接"),
                         QStringLiteral("当前没有可用的数据库连接，操作已取消。\n%1").arg(m_dbError));
    return false;
}
