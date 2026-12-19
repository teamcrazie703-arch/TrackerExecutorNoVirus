#pragma once
#include <QtWidgets>
#include <QApplication>
#include <QMainWindow>
#include <QSplitter>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QTimer>
#include <QStyle>
#include "ipc_client.hpp"

namespace hooks {
    inline bool injectRequested = false;
    inline QString pendingScript;

    inline void onInject() { injectRequested = true; }
    inline void onExecute(const QString& s) { pendingScript = s; }
    inline void onClientAttach() {}
}

// ============================================================
//  Stylesheet globale
// ============================================================
inline const char* kQss = R"(
QMainWindow, QWidget {
    background-color: #0f0d16;
    color: #e0dce8;
    font-family: "Segoe UI", "Consolas", monospace;
    font-size: 13px;
}
QFrame#sidebar {
    background-color: #15121f;
    border-right: 1px solid #2a2438;
}
QListWidget {
    background: transparent;
    border: none;
    outline: none;
    color: #9a92b0;
}
QListWidget::item {
    padding: 10px 14px;
    border-radius: 6px;
    margin: 2px 6px;
}
QListWidget::item:selected {
    background-color: #8f70ed;
    color: white;
}
QListWidget::item:hover:!selected {
    background-color: #221c30;
}
QPlainTextEdit, QTextEdit {
    background-color: #12101a;
    border: 1px solid #2a2438;
    border-radius: 6px;
    color: #c8c0d8;
    selection-background-color: #8f70ed;
    font-family: "Consolas", "Cascadia Code", monospace;
    font-size: 13px;
    padding: 8px;
}
QPushButton {
    background-color: #8f70ed;
    color: white;
    border: none;
    border-radius: 6px;
    padding: 8px 18px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: #a48cf5;
}
QPushButton:pressed {
    background-color: #7a5cd4;
}
QPushButton:disabled {
    background-color: #3a3450;
    color: #6a6280;
}
QLabel#title {
    color: #8f70ed;
    font-size: 16px;
    font-weight: 700;
}
QLabel#status {
    color: #7a728e;
    font-size: 12px;
}
QSplitter::handle {
    background: #2a2438;
    width: 2px;
}
)";

// ============================================================
//  Finestra principale
// ============================================================
class Window : public QMainWindow {
    Q_OBJECT
public:
    Window(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Tracker Workspace");
        setMinimumSize(900, 560);
        resize(1060, 650);

        auto* central = new QWidget(this);
        setCentralWidget(central);
        auto* root = new QHBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // ---------- Sidebar ----------
        auto* side = new QFrame;
        side->setObjectName("sidebar");
        side->setFixedWidth(180);
        auto* sideLay = new QVBoxLayout(side);
        sideLay->setContentsMargins(0, 12, 0, 12);
        sideLay->setSpacing(4);

        auto* title = new QLabel("Tracker Workspace");
        title->setObjectName("title");
        title->setAlignment(Qt::AlignCenter);
        sideLay->addWidget(title);
        sideLay->addSpacing(12);

        tabs = new QListWidget;
        tabs->addItem("<>  Editor");
        tabs->addItem(">   Console");
        tabs->addItem("~   Theme");
        tabs->setCurrentRow(0);
        tabs->setFixedHeight(140);
        sideLay->addWidget(tabs);
        sideLay->addStretch();

        auto* status = new QLabel("Local project");
        status->setObjectName("status");
        status->setAlignment(Qt::AlignCenter);
        sideLay->addWidget(status);

        root->addWidget(side);

        // ---------- Main area ----------
        auto* main = new QWidget;
        auto* mainLay = new QVBoxLayout(main);
        mainLay->setContentsMargins(16, 12, 16, 12);
        mainLay->setSpacing(10);

        // Toolbar
        auto* bar = new QHBoxLayout;
        btnInject = new QPushButton("Inject");
        btnExecute = new QPushButton("Execute");
        btnRefresh = new QPushButton("Refresh PIDs");
        btnInjectAll = new QPushButton("Inject All");
        btnExecuteAll = new QPushButton("Execute All");

        bar->addWidget(btnInject);
        bar->addWidget(btnExecute);
        bar->addWidget(btnRefresh);
        bar->addWidget(btnInjectAll);
        bar->addWidget(btnExecuteAll);
        bar->addStretch();
        mainLay->addLayout(bar);

        lblStatus = new QLabel("Premi Inject per caricare la DLL");
        lblStatus->setObjectName("status");
        mainLay->addWidget(lblStatus);

        // Stack
        stack = new QStackedWidget;

        // ---- Editor page ----
        auto* editorPage = new QWidget;
        auto* edLay = new QVBoxLayout(editorPage);
        edLay->setContentsMargins(0, 0, 0, 0);
        auto* edHeader = new QHBoxLayout;
        edHeader->addWidget(new QLabel("preview.lua"));
        edHeader->addStretch();
        auto* lang = new QLabel("LUA");
        lang->setObjectName("status");
        edHeader->addWidget(lang);
        edLay->addLayout(edHeader);

        editor = new QPlainTextEdit;
        editor->setPlainText(
            "-- Tracker / Workspace\n"
            "-- Demo file\n\n"
            "local project = {\n"
            "  name = \"Tracker UI\",\n"
            "  theme = \"Night\",\n"
            "  mode = \"preview\"\n"
            "}\n"
        );
        edLay->addWidget(editor);
        stack->addWidget(editorPage);

        // ---- Console page ----
        auto* consPage = new QWidget;
        auto* cLay = new QVBoxLayout(consPage);
        cLay->setContentsMargins(0, 0, 0, 0);
        console = new QTextEdit;
        console->setReadOnly(true);
        cLay->addWidget(console);
        auto* clearBtn = new QPushButton("Clear");
        clearBtn->setFixedWidth(100);
        connect(clearBtn, &QPushButton::clicked, console, &QTextEdit::clear);
        cLay->addWidget(clearBtn, 0, Qt::AlignLeft);
        stack->addWidget(consPage);

        // ---- Theme page ----
        auto* themePage = new QWidget;
        auto* tLay = new QVBoxLayout(themePage);
        tLay->setContentsMargins(0, 0, 0, 0);
        tLay->addWidget(new QLabel("Accent color"));
        auto* nightBtn = new QPushButton("Night (default)");
        nightBtn->setFixedWidth(160);
        tLay->addWidget(nightBtn);
        tLay->addStretch();
        stack->addWidget(themePage);

        mainLay->addWidget(stack);
        root->addWidget(main);

        // ---------- Connections ----------
        connect(tabs, &QListWidget::currentRowChanged, stack, &QStackedWidget::setCurrentIndex);

        connect(btnInject, &QPushButton::clicked, this, [this]() {
            hooks::onInject();
            log("[i] Inject richiesto");
            btnInject->setText("Injecting…");
            btnInject->setEnabled(false);
            QTimer::singleShot(2500, this, [this]() {
                btnInject->setText("Injected");
                lblStatus->setText("DLL iniettata");
                attached = true;
            });
        });

        connect(btnExecute, &QPushButton::clicked, this, [this]() {
            if (!attached) {
                log("[!] Roblox non agganciato");
                return;
            }
            QString code = editor->toPlainText();
            hooks::onExecute(code);
            log("[>] Script inviato (" + QString::number(code.size()) + " bytes)");
        });

        connect(btnRefresh, &QPushButton::clicked, this, [this]() {
            auto pids = ipc_client::FindAllRobloxPids();
            log("[i] PIDs trovati: " + QString::number(pids.size()));
            for (auto p : pids)
                log("    • " + QString::number(p));
        });

        connect(btnInjectAll, &QPushButton::clicked, this, [this]() {
            hooks::onInject();
            log("[i] Inject All richiesto");
        });

        connect(btnExecuteAll, &QPushButton::clicked, this, [this]() {
            if (!attached) {
                log("[!] Non agganciato");
                return;
            }
            hooks::onExecute(editor->toPlainText());
            log("[>] Execute All inviato");
        });
    }

private:
    void log(const QString& msg) {
        console->append(msg);
    }

    QListWidget* tabs = nullptr;
    QStackedWidget* stack = nullptr;
    QPlainTextEdit* editor = nullptr;
    QTextEdit* console = nullptr;
    QPushButton* btnInject = nullptr;
    QPushButton* btnExecute = nullptr;
    QPushButton* btnRefresh = nullptr;
    QPushButton* btnInjectAll = nullptr;
    QPushButton* btnExecuteAll = nullptr;
    QLabel* lblStatus = nullptr;
    bool attached = false;
};
