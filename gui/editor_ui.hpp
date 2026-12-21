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
QMainWindow, QWidget {
    background-color: #0e0a16;
    color: #e8e4f0;
    font-family: 'Segoe UI', sans-serif;
    font-size: 13px;
}
QMenuBar {
    background-color: #120c1c;
    color: #c8c0d8;
    border-bottom: 1px solid #2a2038;
    padding: 4px;
}
QMenuBar::item:selected { background-color: #2a2038; }
QTreeWidget {
    background-color: #14101e;
    border: none;
    outline: none;
}
QTreeWidget::item {
    padding: 6px 8px;
    border-radius: 4px;
}
QTreeWidget::item:selected {
    background-color: #6b4fcf;
    color: white;
}
QLineEdit {
    background-color: #1a1526;
    border: 1px solid #2e2640;
    border-radius: 6px;
    padding: 8px 12px;
    color: #d0c8e0;
}
QPlainTextEdit {
    background-color: #0c0814;
    border: 1px solid #2a2038;
    border-radius: 8px;
    padding: 12px;
    font-family: 'Consolas', 'Cascadia Code', monospace;
    font-size: 13px;
    color: #d8d0e8;
}
QPushButton {
    background-color: #2a2240;
    color: #e0d8f0;
    border: 1px solid #3a3250;
    border-radius: 8px;
    padding: 8px 16px;
    font-weight: 600;
}
QPushButton:hover { background-color: #3a2e58; }
QPushButton#primary {
    background-color: #7c5cfc;
    border: none;
    color: white;
}
QPushButton#primary:hover { background-color: #9174ff; }
QPushButton:disabled {
    background-color: #2a2438;
    color: #6a6280;
}
QLabel { color: #b0a8c0; }
QFrame#card {
    background-color: #1a1428;
    border: 1px solid #2e2640;
    border-radius: 12px;
}
QTabBar::tab {
    background: transparent;
    color: #9088a8;
    padding: 10px 18px;
    margin-right: 4px;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:selected {
    color: #c4b0ff;
    border-bottom: 2px solid #7c5cfc;
}
QStatusBar {
    background-color: #120c1c;
    color: #7a7288;
    border-top: 1px solid #2a2038;
}
)";

class Window : public QMainWindow {
    Q_OBJECT
public:
    Window(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Astrix");
        resize(1200, 720);
        setStyleSheet(kQss);

        auto* mb = menuBar();
        mb->addMenu("File");
        mb->addMenu("Edit");
        mb->addMenu("Select");
        mb->addMenu("View");
        mb->addMenu("Go");
        mb->addMenu("Run");
        mb->addMenu("Terminal");
        mb->addMenu("Help");

        auto* central = new QWidget(this);
        setCentralWidget(central);
        auto* root = new QHBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // Sidebar
        auto* sidebar = new QWidget;
        sidebar->setFixedWidth(260);
        sidebar->setStyleSheet("background-color: #120c1c;");
        auto* sideLay = new QVBoxLayout(sidebar);
        sideLay->setContentsMargins(12, 12, 12, 12);
        sideLay->setSpacing(10);

        auto* exploreTitle = new QLabel("Explore");
        exploreTitle->setStyleSheet("font-size: 15px; font-weight: 700; color: #e8e0f8;");
        sideLay->addWidget(exploreTitle);

        auto* search = new QLineEdit;
        search->setPlaceholderText("Search files...");
        sideLay->addWidget(search);

        tree = new QTreeWidget;
        tree->setHeaderHidden(true);
        tree->setIndentation(12);
        new QTreeWidgetItem(tree, QStringList() << "Library");
        new QTreeWidgetItem(tree, QStringList() << "Scripts");
        new QTreeWidgetItem(tree, QStringList() << "Workspace");
        new QTreeWidgetItem(tree, QStringList() << "Auto Execution");
        tree->expandAll();
        sideLay->addWidget(tree, 1);

        root->addWidget(sidebar);

        // Main
        auto* main = new QWidget;
        auto* mainLay = new QVBoxLayout(main);
        mainLay->setContentsMargins(0, 0, 0, 0);
        mainLay->setSpacing(0);

        tabBar = new QTabBar;
        tabBar->addTab("Home");
        tabBar->addTab("Script #1");
        tabBar->addTab("Script #2");
        tabBar->setCurrentIndex(0);
        mainLay->addWidget(tabBar);

        auto* toolRow = new QHBoxLayout;
        toolRow->setContentsMargins(16, 10, 16, 10);
        toolRow->setSpacing(8);

        btnExecute = new QPushButton("Execute");
        btnClear   = new QPushButton("Clear");
        btnOpen    = new QPushButton("Open");
        btnSave    = new QPushButton("Save");
        btnCopy    = new QPushButton("Copy");
        btnSnippet = new QPushButton("Snippet");
        btnClient  = new QPushButton("Client");
        btnStart   = new QPushButton("▶  Start");
        btnStart->setObjectName("primary");
        btnStart->setMinimumWidth(110);

        toolRow->addWidget(btnExecute);
        toolRow->addWidget(btnClear);
        toolRow->addWidget(btnOpen);
        toolRow->addWidget(btnSave);
        toolRow->addWidget(btnCopy);
        toolRow->addWidget(btnSnippet);
        toolRow->addWidget(btnClient);
        toolRow->addStretch();
        toolRow->addWidget(btnStart);
        mainLay->addLayout(toolRow);

        stack = new QStackedWidget;

        // Home
        auto* home = new QWidget;
        auto* homeLay = new QVBoxLayout(home);
        homeLay->setContentsMargins(24, 16, 24, 24);
        homeLay->setSpacing(20);

        auto* welcomeRow = new QHBoxLayout;
        auto* welcome = new QLabel("Welcome to Astrix");
        welcome->setStyleSheet("font-size: 26px; font-weight: 700; color: #f0eaf8;");
        auto* timeBox = new QLabel("ACCOUNT TIME\n6 days remaining");
        timeBox->setAlignment(Qt::AlignCenter);
        timeBox->setStyleSheet(
            "background-color: #1a1428; border: 1px solid #2e2640; border-radius: 10px;"
            "padding: 10px 18px; color: #b0a8c8; font-size: 12px;");
        welcomeRow->addWidget(welcome);
        welcomeRow->addStretch();
        welcomeRow->addWidget(timeBox);
        homeLay->addLayout(welcomeRow);

        auto* cards = new QGridLayout;
        cards->setSpacing(14);

        auto makeCard = [](const QString& title, const QString& sub) {
            auto* f = new QFrame;
            f->setObjectName("card");
            f->setMinimumHeight(90);
            auto* l = new QVBoxLayout(f);
            l->setContentsMargins(18, 16, 18, 16);
            auto* t = new QLabel(title);
            t->setStyleSheet("font-size: 15px; font-weight: 700; color: #e8e0f8;");
            auto* s = new QLabel(sub);
            s->setStyleSheet("color: #9088a8; font-size: 12px;");
            l->addWidget(t);
            l->addWidget(s);
            l->addStretch();
            return f;
        };

        cards->addWidget(makeCard("New Script", "Start with an empty file."), 0, 0);
        cards->addWidget(makeCard("Script Hub", "Browse community scripts."), 0, 1);
        cards->addWidget(makeCard("Start", "Open the client."), 1, 0);
        cards->addWidget(makeCard("Settings", "Customize Astrix."), 1, 1);
        homeLay->addLayout(cards);
        homeLay->addStretch();
        stack->addWidget(home);

        // Editor
        auto* editorPage = new QWidget;
        auto* edLay = new QVBoxLayout(editorPage);
        edLay->setContentsMargins(16, 8, 16, 16);

        lblStatus = new QLabel("Ready — press Start to inject");
        lblStatus->setStyleSheet("color: #8a82a0; padding: 4px 0;");
        edLay->addWidget(lblStatus);

        editor = new QPlainTextEdit;
        editor->setPlainText("-- Astrix Workspace\n\nprint(\"Hello from Astrix\")\n");
        edLay->addWidget(editor, 1);

        console = new QPlainTextEdit;
        console->setReadOnly(true);
        console->setMaximumHeight(140);
        console->setPlaceholderText("Output...");
        edLay->addWidget(console);

        stack->addWidget(editorPage);
        mainLay->addWidget(stack, 1);
        root->addWidget(main, 1);

        statusBar()->showMessage("Ready");
        statusBar()->addPermanentWidget(new QLabel("Luau  |  UTF-8  |  Spaces: 4"));

        attached = false;

        connect(tabBar, &QTabBar::currentChanged, this, [this](int idx) {
            stack->setCurrentIndex(idx == 0 ? 0 : 1);
        });

        hooks::injectResultCb = [this](bool ok, const QString& msg) {
            log(ok ? "[+] " + msg : "[!] " + msg);
            if (ok) {
                btnStart->setText("Attached");
                btnStart->setEnabled(false);
                lblStatus->setText("DLL injected");
                statusBar()->showMessage("Attached");
                attached = true;
            } else {
                btnStart->setText("▶  Start");
                btnStart->setEnabled(true);
                lblStatus->setText(msg);
                statusBar()->showMessage(msg);
                attached = false;
            }
        };

        hooks::executeResultCb = [this](bool ok, const QString& msg) {
            log(ok ? "[>] " + msg : "[!] " + msg);
        };

        connect(btnStart, &QPushButton::clicked, this, [this]() {
            btnStart->setText("Attaching…");
            btnStart->setEnabled(false);
            lblStatus->setText("Looking for Roblox…");
            hooks::onInject();
        });

        connect(btnExecute, &QPushButton::clicked, this, [this]() {
            if (!attached) {
                log("[!] Inject first (press Start)");
                return;
            }
            QString code = editor->toPlainText();
            if (code.trimmed().isEmpty()) {
                log("[!] Empty script");
                return;
            }
            hooks::onExecute(code);
        });

        connect(btnClear, &QPushButton::clicked, this, [this]() {
            editor->clear();
        });
    }

private:
    void log(const QString& msg) {
        console->appendPlainText(msg);
    }

    QTreeWidget* tree = nullptr;
    QTabBar* tabBar = nullptr;
    QStackedWidget* stack = nullptr;
    QPlainTextEdit* editor = nullptr;
    QPlainTextEdit* console = nullptr;
    QPushButton* btnExecute = nullptr;
    QPushButton* btnClear = nullptr;
    QPushButton* btnOpen = nullptr;
    QPushButton* btnSave = nullptr;
    QPushButton* btnCopy = nullptr;
    QPushButton* btnSnippet = nullptr;
    QPushButton* btnClient = nullptr;
    QPushButton* btnStart = nullptr;
    QLabel* lblStatus = nullptr;
    bool attached = false;
};
