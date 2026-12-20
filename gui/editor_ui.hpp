#pragma once
#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QTimer>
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
    background-color: #140f1c;
    color: #e0dce8;
    font-family: 'Segoe UI', sans-serif;
    font-size: 13px;
}
QListWidget {
    background-color: #1a1524;
    border: none;
    outline: none;
    padding: 8px;
}
QListWidget::item {
    padding: 10px 12px;
    border-radius: 6px;
    margin: 2px 0;
}
QListWidget::item:selected {
    background-color: #8f70ed;
    color: white;
}
QPlainTextEdit {
    background-color: #0f0d16;
    border: 1px solid #2a2438;
    border-radius: 8px;
    padding: 10px;
    font-family: 'Consolas', 'Courier New', monospace;
    font-size: 13px;
    color: #d4d0e0;
}
QPushButton {
    background-color: #8f70ed;
    color: white;
    border: none;
    border-radius: 6px;
    padding: 8px 16px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: #a48af0;
}
QPushButton:disabled {
    background-color: #4a4458;
    color: #9a96a8;
}
QLabel {
    color: #a09cac;
}
)";

class Window : public QMainWindow {
    Q_OBJECT
public:
    Window(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Tracker Workspace");
        resize(1060, 650);

        auto* central = new QWidget(this);
        setCentralWidget(central);
        auto* root = new QHBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // Sidebar
        auto* sidebar = new QWidget;
        sidebar->setFixedWidth(200);
        sidebar->setStyleSheet("background-color: #1a1524;");
        auto* sideLay = new QVBoxLayout(sidebar);
        sideLay->setContentsMargins(12, 16, 12, 16);

        auto* sideTitle = new QLabel("WORKSPACE");
        sideTitle->setStyleSheet("color: #7a7488; font-size: 11px; font-weight: 600; letter-spacing: 1px;");
        sideLay->addWidget(sideTitle);

        tabs = new QListWidget;
        tabs->addItem("<>  Editor");
        tabs->addItem(">  Console");
        tabs->addItem("~  Theme");
        tabs->setCurrentRow(0);
        tabs->setFixedHeight(140);
        sideLay->addWidget(tabs);
        sideLay->addStretch();

        auto* localLbl = new QLabel("Local project");
        localLbl->setStyleSheet("color: #5a5468; font-size: 11px;");
        sideLay->addWidget(localLbl);

        root->addWidget(sidebar);

        // Main
        auto* main = new QWidget;
        auto* mainLay = new QVBoxLayout(main);
        mainLay->setContentsMargins(16, 16, 16, 16);
        mainLay->setSpacing(12);

        // Buttons
        auto* btnRow = new QHBoxLayout;
        btnInject = new QPushButton("Inject");
        btnExecute = new QPushButton("Execute");
        auto* btnRefresh = new QPushButton("Refresh PIDs");
        auto* btnInjectAll = new QPushButton("Inject All");
        auto* btnExecuteAll = new QPushButton("Execute All");

        btnRow->addWidget(btnInject);
        btnRow->addWidget(btnExecute);
        btnRow->addWidget(btnRefresh);
        btnRow->addWidget(btnInjectAll);
        btnRow->addWidget(btnExecuteAll);
        btnRow->addStretch();
        mainLay->addLayout(btnRow);

        lblStatus = new QLabel("Premi Inject per caricare la DLL");
        mainLay->addWidget(lblStatus);

        // Stack
        stack = new QStackedWidget;

        editor = new QPlainTextEdit;
        editor->setPlainText(
            "-- Tracker / Workspace\n"
            "-- Demo file, read-only\n\n"
            "local project = {\n"
            "  name = \"Tracker UI\",\n"
            "  theme = \"Night\",\n"
            "  mode = \"preview\"\n"
            "}\n"
        );
        stack->addWidget(editor);

        console = new QPlainTextEdit;
        console->setReadOnly(true);
        stack->addWidget(console);

        auto* themePage = new QLabel("Theme panel (placeholder)");
        themePage->setAlignment(Qt::AlignCenter);
        stack->addWidget(themePage);

        mainLay->addWidget(stack, 1);
        root->addWidget(main, 1);

        // Tab switch
        connect(tabs, &QListWidget::currentRowChanged, stack, &QStackedWidget::setCurrentIndex);

        // State
        attached = false;

        hooks::injectResultCb = [this](bool ok, const QString& msg) {
            log(ok ? "[+] " + msg : "[!] " + msg);
            if (ok) {
                btnInject->setText("Injected");
                btnInject->setEnabled(false);
                lblStatus->setText("DLL iniettata");
                attached = true;
            } else {
                btnInject->setText("Inject");
                btnInject->setEnabled(true);
                lblStatus->setText(msg);
                attached = false;
            }
        };

        hooks::executeResultCb = [this](bool ok, const QString& msg) {
            log(ok ? "[>] " + msg : "[!] " + msg);
        };

        connect(btnInject, &QPushButton::clicked, this, [this]() {
            btnInject->setText("Injecting…");
            btnInject->setEnabled(false);
            lblStatus->setText("Cerco Roblox…");
            hooks::onInject();
        });

        connect(btnExecute, &QPushButton::clicked, this, [this]() {
            if (!attached) {
                log("[!] Devi prima iniettare con successo");
                return;
            }
            QString code = editor->toPlainText();
            if (code.trimmed().isEmpty()) {
                log("[!] Script vuoto");
                return;
            }
            hooks::onExecute(code);
        });
    }

private:
    void log(const QString& msg) {
        console->appendPlainText(msg);
    }

    QListWidget* tabs = nullptr;
    QStackedWidget* stack = nullptr;
    QPlainTextEdit* editor = nullptr;
    QPlainTextEdit* console = nullptr;
    QPushButton* btnInject = nullptr;
    QPushButton* btnExecute = nullptr;
    QLabel* lblStatus = nullptr;
    bool attached = false;
};
