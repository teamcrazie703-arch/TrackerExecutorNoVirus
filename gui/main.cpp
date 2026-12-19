#include <QApplication>
#include <QTimer>
#include "editor_ui.hpp"
#include "ipc_client.hpp"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyleSheet(kQss);

    Window w;
    w.resize(1060, 650);
    w.show();

    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&]() {
        if (hooks::injectRequested) {
            hooks::injectRequested = false;
            auto pids = ipc_client::FindAllRobloxPids();
            if (pids.empty()) return;
            ipc_client::InjectDll(pids[0], ipc_client::GetTrackerDllPath());
        }
        if (!hooks::pendingScript.isEmpty()) {
            QString s = hooks::pendingScript;
            hooks::pendingScript.clear();
            auto pids = ipc_client::FindAllRobloxPids();
            if (pids.empty()) return;
            ipc_client::SendScript(pids[0], s.toStdString());
        }
    });
    timer.start(50);

    return app.exec();
}
