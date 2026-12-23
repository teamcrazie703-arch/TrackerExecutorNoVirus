#include <QApplication>
#include <QTimer>
#include "editor_ui.hpp"
#include "ipc_client.hpp"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyleSheet(kQss);

    Window w;
    w.resize(1200, 720);
    w.show();

    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&]() {
        if (hooks::injectRequested) {
            hooks::injectRequested = false;

            auto pids = ipc_client::FindAllRobloxPids();
            if (pids.empty()) {
                hooks::onInjectResult(false, "Roblox not found");
                return;
            }

            std::wstring dll = ipc_client::GetTrackerDllPath();
            if (!ipc_client::InjectDll(pids[0], dll)) {
                hooks::onInjectResult(false, "Inject failed (OpenProcess/LoadLibrary)");
                return;
            }

            bool ready = false;
            for (int i = 0; i < 80; ++i) {
                if (ipc_client::IsInjected(pids[0])) { ready = true; break; }
                Sleep(100);
            }

            if (ready)
                hooks::onInjectResult(true, "Injected PID " + QString::number(pids[0]));
            else
                hooks::onInjectResult(false, "No pipe — open tracker_debug.txt next to tracker.dll");
        }

        if (!hooks::pendingScript.isEmpty()) {
            QString code = hooks::pendingScript;
            hooks::pendingScript.clear();

            auto pids = ipc_client::FindAllRobloxPids();
            if (pids.empty()) {
                hooks::onExecuteResult(false, "Roblox not found");
                return;
            }
            if (!ipc_client::IsInjected(pids[0])) {
                hooks::onExecuteResult(false, "Not injected");
                return;
            }
            bool ok = ipc_client::SendScript(pids[0], code.toStdString());
            hooks::onExecuteResult(ok, ok ? "Script sent" : "Pipe write failed");
        }
    });
    timer.start(40);

    return app.exec();
}
