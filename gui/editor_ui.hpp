#pragma once
#include <QtWidgets>
#include "ipc_client.hpp"

namespace hooks {
    inline bool injectRequested = false;
    inline QString pendingScript;
    inline void onInject() { injectRequested = true; }
    inline void onExecute(const QString& s) { pendingScript = s; }
    inline void onClientAttach() {}
}

static const char* kQss = R"QSS(
* { color:#ece6ff; font-family:'Inter','Segoe UI'; font-size:13px; }
QLabel#h1 { font-size:26px; font-weight:700; }
QLabel#muted { color:#9a8db8; }
QFrame#panel { background:rgba(10,6,18,.55); border:1px solid rgba(139,92,246,.22); border-radius:14px; }
QFrame#card, QPushButton#card { background:rgba(24,13,42,.78); border:1px solid rgba(139,92,246,.30); border-radius:14px; text-align:left; }
QPushButton#card:hover { border-color:#a855f7; }
QPushButton { background:rgba(30,16,52,.9); border:1px solid rgba(139,92,246,.35); border-radius:10px; padding:7px 14px; }
QPushButton:hover { border-color:#a855f7; }
QPushButton:disabled { color:#5e5478; border-color:rgba(139,92,246,.15); }
QPushButton#primary { background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #7c3aed,stop:1 #a855f7); border-color:rgba(216,190,255,.5); font-weight:600; color:white; }
QPushButton#primary:disabled { background:rgba(124,58,237,.25); color:#c9b8ec; }
QLineEdit, QInputDialog QLineEdit { background:rgba(10,6,18,.9); border:1px solid rgba(139,92,246,.30); border-radius:10px; padding:8px 12px; selection-background-color:#7c3aed; }
QLineEdit:focus { border-color:#a855f7; }
QPlainTextEdit { background:transparent; border:none; font-family:'JetBrains Mono','Consolas'; font-size:14px; selection-background-color:#6d28d9; }
QTabBar::tab { background:transparent; padding:9px 10px 9px 16px; color:#9a8db8; border-bottom:2px solid transparent; }
QTabBar::tab:selected { color:white; border-bottom:2px solid #a855f7; }
QTabBar::close-button { image:none; }
QListWidget { background:transparent; border:none; }
QListWidget::item { padding:6px 8px; border-radius:8px; }
QListWidget::item:selected { background:rgba(124,58,237,.30); color:white; }
QGroupBox { border:1px solid rgba(139,92,246,.25); border-radius:12px; margin-top:12px; padding-top:14px; font-weight:600; }
QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 4px; }
QCheckBox { padding:4px 2px; }
QCheckBox::indicator { width:16px; height:16px; border-radius:4px; border:1px solid rgba(139,92,246,.45); background:rgba(10,6,18,.9); }
QCheckBox::indicator:checked { background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #7c3aed,stop:1 #a855f7); }
QToolButton#rail { border-radius:12px; padding:10px; font-size:17px; color:#9a8db8; border:none; }
QToolButton#win { border:none; padding:6px 14px; }
QToolButton#win:hover { background:rgba(168,85,247,.25); }
QMenuBar { background:transparent; }
QMenuBar::item { padding:6px 9px; color:#9a8db8; background:transparent; }
QMenu { background:#140b24; border:1px solid rgba(139,92,246,.30); border-radius:10px; padding:6px; }
QMenu::item { padding:7px 22px 7px 14px; border-radius:8px; }
QMenu::item:selected { background:rgba(124,58,237,.35); }
QScrollBar:vertical { width:8px; background:transparent; }
QScrollBar::handle:vertical { background:rgba(168,85,247,.35); border-radius:4px; }
)QSS";

class Bg : public QWidget {
public:
    using QWidget::QWidget;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#07040d"));
        auto glow = [&](qreal fx, qreal fy, qreal fr, QColor c) {
            QRadialGradient g(width() * fx, height() * fy, width() * fr);
            c.setAlpha(110); g.setColorAt(0, c);
            c.setAlpha(0);   g.setColorAt(1, c);
            p.fillRect(rect(), g);
        };
        glow(.20, .15, .60, QColor("#7c3aed"));
        glow(.90, .80, .50, QColor("#a21caf"));
        glow(.50, 1.05, .70, QColor("#4c1d95"));
        p.setPen(QPen(QColor(190, 160, 255, 40), 2));
        for (int y = 14; y < height(); y += 26)
            for (int x = 14; x < width(); x += 26) p.drawPoint(x, y);
    }
};

class Lua : public QSyntaxHighlighter {
public:
    using QSyntaxHighlighter::QSyntaxHighlighter;
protected:
    void highlightBlock(const QString& t) override {
        struct R { QRegularExpression re; QColor c; };
        static const QVector<R> rules = {
            {QRegularExpression(R"(\b(local|function|end|if|then|else|elseif|for|while|do|return|in|and|or|not|nil|true|false)\b)"), QColor("#c084fc")},
            {QRegularExpression(R"(\b\d+(\.\d+)?\b)"), QColor("#f0abfc")},
            {QRegularExpression(R"("[^"]*"|'[^']*')"), QColor("#86efac")},
            {QRegularExpression(R"(--[^\n]*)"), QColor("#6b5f8a")}};
        for (const auto& r : rules) {
            auto it = r.re.globalMatch(t);
            while (it.hasNext()) { auto m = it.next(); setFormat(m.capturedStart(), m.capturedLength(), r.c); }
        }
    }
};

class Title : public QWidget {
public:
    explicit Title(QWidget* w) : QWidget(w) {
        auto* l = new QHBoxLayout(this); l->setContentsMargins(14, 4, 4, 4); l->setSpacing(10);
        auto* logo = new QLabel("<b style='font-size:17px'>A</b>");
        l->addWidget(logo);
        auto* mb = new QMenuBar;
        for (auto t : {"File", "Edit", "Selection", "View", "Go", "Run", "Terminal", "Help"}) mb->addMenu(t);
        l->addWidget(mb); l->addStretch();
        auto add = [&](const char* t, auto fn) {
            auto* b = new QToolButton; b->setObjectName("win"); b->setText(t);
            connect(b, &QToolButton::clicked, w, fn); l->addWidget(b);
        };
        add("—", [w] { w->showMinimized(); });
        add("▢", [w] { w->isMaximized() ? w->showNormal() : w->showMaximized(); });
        add("✕", [w] { w->close(); });
    }
protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) window()->windowHandle()->startSystemMove();
    }
};

static QPushButton* tile(const QString& t, const QString& s) {
    auto* b = new QPushButton; b->setObjectName("card"); b->setMinimumHeight(88); b->setCursor(Qt::PointingHandCursor);
    auto* l = new QVBoxLayout(b); l->setContentsMargins(18, 14, 18, 14);
    auto* a = new QLabel("<b style='font-size:15px'>" + t + "</b>");
    auto* d = new QLabel(s); d->setObjectName("muted");
    a->setAttribute(Qt::WA_TransparentForMouseEvents); d->setAttribute(Qt::WA_TransparentForMouseEvents);
    l->addWidget(a); l->addWidget(d); l->addStretch();
    return b;
}

static QCheckBox* opt(QVBoxLayout* into, const QString& label, const QString& key, bool def,
                       std::function<void(bool)> onToggle = nullptr) {
    QSettings s("Astrix", "Astrix");
    auto* c = new QCheckBox(label);
    c->setChecked(s.value(key, def).toBool());
    QObject::connect(c, &QCheckBox::toggled, c, [key, onToggle](bool v) {
        QSettings s("Astrix", "Astrix"); s.setValue(key, v);
        if (onToggle) onToggle(v);
    });
    into->addWidget(c);
    return c;
}

class EditorArea : public QFrame {
    Q_OBJECT
public:
    EditorArea() {
        setObjectName("panel");
        auto* root = new QVBoxLayout(this); root->setContentsMargins(0, 0, 0, 0); root->setSpacing(0);

        tabBar_ = new QTabBar; tabBar_->setExpanding(false); tabBar_->setTabsClosable(true);
        tabBar_->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(tabBar_, &QTabBar::customContextMenuRequested, this, &EditorArea::showTabMenu);
        connect(tabBar_, &QTabBar::tabCloseRequested, this, &EditorArea::closeTab);
        connect(tabBar_, &QTabBar::currentChanged, this, &EditorArea::onTabChanged);
        root->addWidget(tabBar_);

        auto* tb = new QHBoxLayout; tb->setContentsMargins(12, 8, 12, 8);
        auto mk = [&](const QString& n) { auto* b = new QPushButton(n); tb->addWidget(b); return b; };
        btnInject_  = mk("Inject");   connect(btnInject_,  &QPushButton::clicked, this, [] { hooks::onInject(); });
        btnClear_   = mk("Clear");    connect(btnClear_,   &QPushButton::clicked, this, &EditorArea::clearCurrent);
        btnOpen_    = mk("Open");     connect(btnOpen_,    &QPushButton::clicked, this, &EditorArea::openFile);
        btnSave_    = mk("Save");     connect(btnSave_,    &QPushButton::clicked, this, &EditorArea::saveCurrent);
        btnCopy_    = mk("Copy");     connect(btnCopy_,    &QPushButton::clicked, this, &EditorArea::copyCurrent);
        btnSnip_    = mk("Snippets"); connect(btnSnip_,    &QPushButton::clicked, this, &EditorArea::showSnippets);
        btnClient_  = mk("Client");   connect(btnClient_,  &QPushButton::clicked, this, [] { hooks::onClientAttach(); });
        tb->addStretch();
        btnExecute_ = new QPushButton("▶  Execute"); btnExecute_->setObjectName("primary");
        connect(btnExecute_, &QPushButton::clicked, this, &EditorArea::executeCurrent);
        tb->addWidget(btnExecute_);
        root->addLayout(tb);

        stack_ = new QStackedWidget;
        root->addWidget(stack_, 1);

        addFixedTab(buildHome(), "Home");
        tabBar_->setTabButton(0, QTabBar::RightSide, nullptr);
        updateToolbarEnabled();
    }

    QListWidget* explorer() { if (!explorer_) explorer_ = new QListWidget; return explorer_; }

    void newScript() {
        auto* ed = new QPlainTextEdit;
        new Lua(ed->document());
        ed->setPlaceholderText("-- Write your script here");
        ed->setLineWrapMode(QSettings("Astrix", "Astrix").value("editor/wordWrap", false).toBool()
                             ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
        scriptEditors_.push_back(ed);
        connect(ed, &QPlainTextEdit::textChanged, this, [this]() { emit scriptEdited(true); });
        stack_->addWidget(ed);
        int ti = tabBar_->insertTab(settingsIndex_ > 0 ? settingsIndex_ : tabBar_->count(),
                                     QString("Script #%1").arg(scriptCounter_++));
        tabBar_->setCurrentIndex(ti);
        syncExplorer();
    }

    void openSettings() {
        if (settingsIndex_ > 0) { tabBar_->setCurrentIndex(settingsIndex_); return; }
        stack_->addWidget(buildSettings());
        settingsIndex_ = tabBar_->addTab("Settings");
        tabBar_->setCurrentIndex(settingsIndex_);
    }

    void setWordWrapOnAllScripts(bool on) {
        for (auto* ed : scriptEditors_)
            ed->setLineWrapMode(on ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    }

signals:
    void scriptEdited(bool editing);

private:
    QTabBar* tabBar_;
    QStackedWidget* stack_;
    QListWidget* explorer_ = nullptr;
    QPushButton *btnInject_, *btnClear_, *btnOpen_, *btnSave_, *btnCopy_, *btnSnip_, *btnClient_, *btnExecute_;
    QVector<QPlainTextEdit*> scriptEditors_;
    QMap<QPlainTextEdit*, QString> filePaths_;
    int settingsIndex_ = -1;
    int scriptCounter_ = 1;

    void addFixedTab(QWidget* page, const QString& name) {
        stack_->addWidget(page);
        tabBar_->addTab(name);
    }
    bool isScriptTab(int i) const {
        auto* w = stack_->widget(i);
        return w && qobject_cast<QPlainTextEdit*>(w);
    }
    QPlainTextEdit* currentEditor() const {
        return qobject_cast<QPlainTextEdit*>(stack_->currentWidget());
    }
    void onTabChanged(int i) {
        if (i >= 0) stack_->setCurrentIndex(i);
        updateToolbarEnabled();
    }
    void updateToolbarEnabled() {
        bool script = currentEditor() != nullptr;
        for (auto* b : {btnClear_, btnSave_, btnCopy_, btnExecute_}) b->setEnabled(script);
    }
    void closeTab(int i) {
        if (i == 0) return;
        auto* w = stack_->widget(i);
        if (auto* ed = qobject_cast<QPlainTextEdit*>(w)) { scriptEditors_.removeOne(ed); filePaths_.remove(ed); }
        if (i == settingsIndex_) settingsIndex_ = -1;
        stack_->removeWidget(w);
        w->deleteLater();
        tabBar_->removeTab(i);
        if (settingsIndex_ > i) settingsIndex_--;
        syncExplorer();
        updateToolbarEnabled();
    }
    void showTabMenu(const QPoint& pos) {
        int i = tabBar_->tabAt(pos);
        if (i <= 0 || !isScriptTab(i)) return;
        QMenu menu;
        QAction* rename = menu.addAction("Rename");
        QAction* close  = menu.addAction("Close");
        QAction* chosen = menu.exec(tabBar_->mapToGlobal(pos));
        if (chosen == rename) {
            bool ok = false;
            QString cur = tabBar_->tabText(i);
            QString name = QInputDialog::getText(this, "Rename tab", "New name:", QLineEdit::Normal, cur, &ok);
            if (ok && !name.trimmed().isEmpty()) { tabBar_->setTabText(i, name.trimmed()); syncExplorer(); }
        } else if (chosen == close) closeTab(i);
    }
    void syncExplorer() {
        if (!explorer_) return;
        explorer_->clear();
        for (int i = 0; i < tabBar_->count(); ++i) {
            if (!isScriptTab(i)) continue;
            auto* it = new QListWidgetItem(tabBar_->tabText(i));
            it->setData(Qt::UserRole, i);
            explorer_->addItem(it);
        }
        connect(explorer_, &QListWidget::itemClicked, this, [this](QListWidgetItem* it) {
            tabBar_->setCurrentIndex(it->data(Qt::UserRole).toInt());
        }, Qt::UniqueConnection);
    }
    void clearCurrent()  { if (auto* ed = currentEditor()) ed->clear(); }
    void copyCurrent()   { if (auto* ed = currentEditor()) QGuiApplication::clipboard()->setText(ed->toPlainText()); }
    void executeCurrent() { if (auto* ed = currentEditor()) hooks::onExecute(ed->toPlainText()); }
    void openFile() {
        QString path = QFileDialog::getOpenFileName(this, "Open script", {}, "Luau / Lua (*.lua *.luau *.txt);;All files (*)");
        if (path.isEmpty()) return;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { QMessageBox::warning(this, "Open", "Couldn't read that file."); return; }
        auto* ed = new QPlainTextEdit(QString::fromUtf8(f.readAll()));
        new Lua(ed->document());
        connect(ed, &QPlainTextEdit::textChanged, this, [this]() { emit scriptEdited(true); });
        scriptEditors_.push_back(ed);
        filePaths_[ed] = path;
        stack_->addWidget(ed);
        int ti = tabBar_->insertTab(settingsIndex_ > 0 ? settingsIndex_ : tabBar_->count(), QFileInfo(path).fileName());
        tabBar_->setCurrentIndex(ti);
        syncExplorer();
    }
    void saveCurrent() {
        auto* ed = currentEditor(); if (!ed) return;
        QString path = filePaths_.value(ed);
        if (path.isEmpty()) {
            path = QFileDialog::getSaveFileName(this, "Save script", {}, "Luau (*.luau);;Lua (*.lua);;Text (*.txt)");
            if (path.isEmpty()) return;
            filePaths_[ed] = path;
            int i = stack_->indexOf(ed); if (i >= 0) tabBar_->setTabText(i, QFileInfo(path).fileName());
            syncExplorer();
        }
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) f.write(ed->toPlainText().toUtf8());
        else QMessageBox::warning(this, "Save", "Couldn't write that file.");
    }
    void showSnippets() {
        auto* ed = currentEditor(); if (!ed) return;
        QMenu menu;
        QMap<QString, QString> snips = {
            {"print(...)", "print(\"\")"},
            {"for loop", "for i = 1, 10 do\n    \nend"},
            {"local function", "local function name()\n    \nend"},
            {"pcall", "local ok, err = pcall(function()\n    \nend)"},
        };
        for (auto it = snips.constBegin(); it != snips.constEnd(); ++it) {
            QAction* a = menu.addAction(it.key());
            connect(a, &QAction::triggered, ed, [ed, v = it.value()] { ed->insertPlainText(v); });
        }
        menu.exec(QCursor::pos());
    }
    QWidget* buildHome() {
        auto* w = new QWidget; auto* v = new QVBoxLayout(w); v->setContentsMargins(26, 22, 26, 22); v->setSpacing(14);
        auto* top = new QHBoxLayout;
        auto* h = new QLabel("Welcome to Astrix"); h->setObjectName("h1");
        top->addWidget(h); top->addStretch();
        auto* acct = tile("Account time", "6 days remaining"); acct->setAttribute(Qt::WA_TransparentForMouseEvents);
        acct->setMaximumWidth(220); top->addWidget(acct);
        v->addLayout(top);
        auto* g = new QGridLayout; g->setSpacing(14);
        auto* bNew = tile("New script", "Start with an empty file.");
        connect(bNew, &QPushButton::clicked, this, &EditorArea::newScript);
        auto* bSet = tile("Settings", "Customize Astrix.");
        connect(bSet, &QPushButton::clicked, this, &EditorArea::openSettings);
        g->addWidget(bNew, 0, 0); g->addWidget(bSet, 0, 1);
        v->addLayout(g); v->addStretch();
        return w;
    }
    QWidget* buildSettings() {
        auto* w = new QWidget; auto* v = new QVBoxLayout(w); v->setContentsMargins(26, 22, 26, 22); v->setSpacing(16);
        auto* h = new QLabel("Settings"); h->setObjectName("h1"); v->addWidget(h);

        auto* gGeneral = new QGroupBox("General"); auto* gl = new QVBoxLayout(gGeneral);
        opt(gl, "Auto Inject",             "general/autoInject", false);
        opt(gl, "Auto Execute",            "general/autoExecute", false);
        opt(gl, "Auto Attach",             "general/autoAttach", true);
        opt(gl, "Save last script on exit","general/saveLast", true);
        opt(gl, "Discord Rich Presence",   "general/discordRpc", true);
        v->addWidget(gGeneral);

        auto* gEditor = new QGroupBox("Editor"); auto* el = new QVBoxLayout(gEditor);
        opt(el, "Word wrap", "editor/wordWrap", false, [this](bool on) { setWordWrapOnAllScripts(on); });
        opt(el, "Auto indent", "editor/autoIndent", true);
        opt(el, "Show minimap", "editor/minimap", false);
        v->addWidget(gEditor);

        auto* gAdv = new QGroupBox("Advanced"); auto* al = new QVBoxLayout(gAdv);
        opt(al, "Anti-crash patch",           "advanced/antiCrash", true);
        opt(al, "Debug console",              "advanced/debugConsole", false);
        opt(al, "Clear console on execute",   "advanced/clearOnExecute", true);
        opt(al, "Fast load mode",             "advanced/fastLoad", false);
        v->addWidget(gAdv);

        v->addStretch();
        return w;
    }
};

class Window : public QMainWindow {
    Q_OBJECT
public:
    Window() {
        setWindowFlag(Qt::FramelessWindowHint); setWindowTitle("Astrix");
        auto* root = new Bg; setCentralWidget(root);
        auto* v = new QVBoxLayout(root); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(0);
        v->addWidget(new Title(this));
        auto* body = new QHBoxLayout; body->setContentsMargins(8, 8, 8, 8); body->setSpacing(8);
        v->addLayout(body, 1);

        auto* ex = new QFrame; ex->setObjectName("panel"); ex->setFixedWidth(230);
        auto* ev = new QVBoxLayout(ex);
        ev->addWidget(new QLabel("<b style='font-size:17px'>Explorer</b>"));
        editor_ = new EditorArea;
        connect(editor_, &EditorArea::scriptEdited, this, &Window::scriptEdited);
        ev->addWidget(editor_->explorer(), 1);
        body->addWidget(ex);
        body->addWidget(editor_, 1);

        auto* sb = new QHBoxLayout; sb->setContentsMargins(14, 4, 4, 4);
        auto* st = new QLabel("Ready"); st->setObjectName("muted"); sb->addWidget(st); sb->addStretch();
        sb->addWidget(new QLabel("Luau")); sb->addWidget(new QLabel("UTF-8")); sb->addWidget(new QLabel("Spaces: 4"));
        sb->addWidget(new QSizeGrip(this));
        v->addLayout(sb);
    }
signals:
    void scriptEdited(bool editing);
private:
    EditorArea* editor_ = nullptr;
};
