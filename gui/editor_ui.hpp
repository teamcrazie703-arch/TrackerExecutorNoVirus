#pragma once
#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QLineEdit>
#include <QTabBar>
#include <QFrame>
#include <QTreeWidget>
#include <QStatusBar>
#include <QMenuBar>
#include <functional>
#include <QString>

namespace hooks {
    inline bool injectRequested = false;
    inline QString pendingScript;
    inline std::function<void(bool, const QString&)> injectResultCb;
    inline std::function<void(bool, const QString&)> executeResultCb;

    inline void onInject() { injectRequested = true; }
    inline void onExecute(const QString& s) { pendingScript = s; }
    inline void onInjectResult(bool ok, const QString& msg) {
        if (injectResultCb) injectResultCb(ok, msg);
    }
    inline void onExecuteResult(bool ok, const QString& msg) {
        if (executeResultCb) executeResultCb(ok, msg);
    }
}

inline const char* kQss = R"(
QMainWindow, QWidget { background-color: #0e0a16; color: #e8e4f0; font-family: 'Segoe UI'; font-size: 13px; }
QMenuBar { background-color: #120c1c; color: #c8c0d8; border-bottom: 1px solid #2a2038; }
QMenuBar::item:selected { background-color: #2a2038; }
QTreeWidget { background-color: #14101e; border: none; }
QTreeWidget::item { padding: 6px 8px; border-radius: 4px; }
QTreeWidget::item:selected { background-color: #6b4fcf; color: white; }
QLineEdit { background-color: #1a1526; border: 1px solid #2e2640; border-radius: 6px; padding: 8px 12px; color: #d0c8e0; }
QPlainTextEdit { background-color: #0c0814; border: 1px solid #2a2038; border-radius: 8px; padding: 12px; font-family: Consolas; font-size: 13px; color: #d8d0e8; }
QPushButton { background-color: #2a2240; color: #e0d8f0; border: 1px solid #3a3250; border-radius: 8px; padding: 8px 16px; font-weight: 600; }
QPushButton:hover { background-color: #3a2e58; }
QPushButton#primary { background-color: #7c5cfc; border: none; color: white; }
QPushButton#primary:hover { background-color: #9174ff; }
QPushButton:disabled { background-color: #2a2438; color: #6a6280; }
QLabel { color: #b0a8c0; }
QFrame#card { background-color: #1a1428; border: 1px solid #2e2640; border-radius: 12px; }
QTabBar::tab { background: transparent; color: #9088a8; padding: 10px 18px; border-bottom: 2px solid transparent; }
QTabBar::tab:selected { color: #c4b0ff; border-bottom: 2px solid #7c5cfc; }
QStatusBar { background-color: #120c1c; color: #7a7288; }
)";

class Window : public QMainWindow {
    Q_OBJECT
public:
    Window(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Astrix");
        resize(1200, 720);
        setStyleSheet(kQss);

        menuBar()->addMenu("File");
        menuBar()->addMenu("Edit");
        menuBar()->addMenu("Run");
        menuBar()->addMenu("Help");

        auto* central = new QWidget(this);
        setCentralWidget(central);
        auto* root = new QHBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        auto* sidebar = new QWidget;
        sidebar->setFixedWidth(240);
        sidebar->setStyleSheet("background-color: #120c1c;");
        auto* sideLay = new QVBoxLayout(sidebar);
        sideLay->setContentsMargins(12, 12, 12, 12);
        auto* explore = new QLabel("Explore");
        explore->setStyleSheet("font-size: 15px; font-weight: 700; color: #e8e0f8;");
        sideLay->addWidget(explore);
        auto* search = new QLineEdit;
        search->setPlaceholderText("Search files...");
        sideLay->addWidget(search);
        auto* tree = new QTreeWidget;
        tree->setHeaderHidden(true);
        new QTreeWidgetItem(tree, QStringList() << "Library");
        new QTreeWidgetItem(tree, QStringList() << "Scripts");
        new QTreeWidgetItem(tree, QStringList() << "Workspace");
        tree->expandAll();
        sideLay->addWidget(tree, 1);
        root->addWidget(sidebar);

        auto* main = new QWidget;
        auto* mainLay = new QVBoxLayout(main);
        mainLay->setContentsMargins(0, 0, 0, 0);
        mainLay->setSpacing(0);

        tabBar = new QTabBar;
        tabBar->addTab("Home");
        tabBar->addTab("Script #1");
        mainLay->addWidget(tabBar);

        auto* tools = new QHBoxLayout;
        tools->setContentsMargins(16, 10, 16, 10);
        btnExecute = new QPushButton("Execute");
        btnClear = new QPushButton("Clear");
        btnStart = new QPushButton("Start");
        btnStart->setObjectName("primary");
        tools->addWidget(btnExecute);
        tools->addWidget(btnClear);
        tools->addStretch();
        tools->addWidget(btnStart);
        mainLay->addLayout(tools);

        stack = new QStackedWidget;

        auto* home = new QWidget;
        auto* homeLay = new QVBoxLayout(home);
        homeLay->setContentsMargins(24, 16, 24, 24);
        auto* welcome = new QLabel("Welcome to Astrix");
        welcome->setStyleSheet("font-size: 26px; font-weight: 700; color: #f0eaf8;");
        homeLay->addWidget(welcome);
        homeLay->addStretch();
        stack->addWidget(home);

        auto* edPage = new QWidget;
        auto* edLay = new QVBoxLayout(edPage);
        edLay->setContentsMargins(16, 8, 16, 16);
        lblStatus = new QLabel("Ready — press Start to inject");
        edLay->addWidget(lblStatus);
        editor = new QPlainTextEdit;
        editor->setPlainText("print(\"hello\")\n");
        edLay->addWidget(editor, 1);
        console = new QPlainTextEdit;
        console->setReadOnly(true);
        console->setMaximumHeight(140);
        edLay->addWidget(console);
        stack->addWidget(edPage);

        mainLay->addWidget(stack, 1);
        root->addWidget(main, 1);
        statusBar()->showMessage("Ready");

        attached = false;
        connect(tabBar, &QTabBar::currentChanged, this, [this](int i) {
            stack->setCurrentIndex(i == 0 ? 0 : 1);
        });

        hooks::injectResultCb = [this](bool ok, const QString& msg) {
            console->appendPlainText(ok ? "[+] " + msg : "[!] " + msg);
            if (ok) {
                btnStart->setText("Attached");
                btnStart->setEnabled(false);
                lblStatus->setText("Injected");
                attached = true;
            } else {
                btnStart->setText("Start");
                btnStart->setEnabled(true);
                lblStatus->setText(msg);
                attached = false;
            }
        };
        hooks::executeResultCb = [this](bool ok, const QString& msg) {
            console->appendPlainText(ok ? "[>] " + msg : "[!] " + msg);
        };

        connect(btnStart, &QPushButton::clicked, this, [this]() {
            btnStart->setText("...");
            btnStart->setEnabled(false);
            lblStatus->setText("Injecting...");
            hooks::onInject();
        });
        connect(btnExecute, &QPushButton::clicked, this, [this]() {
            if (!attached) { console->appendPlainText("[!] Start first"); return; }
            QString code = editor->toPlainText();
            if (code.trimmed().isEmpty()) { console->appendPlainText("[!] Empty"); return; }
            hooks::onExecute(code);
        });
        connect(btnClear, &QPushButton::clicked, this, [this]() { editor->clear(); });
    }

private:
    QTabBar* tabBar{};
    QStackedWidget* stack{};
    QPlainTextEdit* editor{};
    QPlainTextEdit* console{};
    QPushButton* btnExecute{};
    QPushButton* btnClear{};
    QPushButton* btnStart{};
    QLabel* lblStatus{};
    bool attached{};
};
