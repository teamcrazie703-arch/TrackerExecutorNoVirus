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
            if (pids.empty()) {
                hooks::onInjectResult(false, "Roblox non trovato");
                return;
            }

            std::wstring dllPath = ipc_client::GetTrackerDllPath();
            bool injected = ipc_client::InjectDll(pids[0], dllPath);

            if (!injected) {
                hooks::onInjectResult(false, "Inject fallito (OpenProcess / LoadLibrary)");
                return;
            }

            bool pipeReady = false;
            for (int i = 0; i < 50; ++i) {
                if (ipc_client::IsInjected(pids[0])) {
                    pipeReady = true;
                    break;
                }
                Sleep(100);
            }

            if (pipeReady)
                hooks::onInjectResult(true, "DLL iniettata correttamente (PID " + QString::number(pids[0]) + ")");
            else
                hooks::onInjectResult(false, "DLL caricata ma bootstrap non ha creato la pipe");
        }

        if (!hooks::pendingScript.isEmpty()) {
            QString code = hooks::pendingScript;
            hooks::pendingScript.clear();

            auto pids = ipc_client::FindAllRobloxPids();
            if (pids.empty()) {
                hooks::onExecuteResult(false, "Roblox non trovato");
                return;
            }

            if (!ipc_client::IsInjected(pids[0])) {
                hooks::onExecuteResult(false, "DLL non presente nel processo");
                return;
            }

            bool sent = ipc_client::SendScript(pids[0], code.toStdString());
            if (sent)
                hooks::onExecuteResult(true, "Script inviato (" + QString::number(code.size()) + " bytes)");
            else
                hooks::onExecuteResult(false, "Impossibile scrivere sulla pipe");
        }
    });
    timer.start(40);

    return app.exec();
}
