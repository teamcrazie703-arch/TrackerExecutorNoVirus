#include <QApplication>
#include <QTimer>
#include "editor_ui.hpp"
#include "ipc_client.hpp"
#include "discord_presence.hpp"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyleSheet(kQss);

    Window w;
    w.resize(1060, 650);
    w.show();

    discord_presence::Init("123456789012345678");
    discord_presence::SetState(discord_presence::State::Idle);

    QTimer writeTimer;
    writeTimer.setSingleShot(true);
    writeTimer.setInterval(2500);
    QObject::connect(&w, &Window::scriptEdited, [&](bool editing) {
        if (editing) { discord_presence::SetWriting(true); writeTimer.start(); }
    });
    QObject::connect(&writeTimer, &QTimer::timeout, [&]() { discord_presence::SetWriting(false); });

    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&]() {
        discord_presence::Tick();
        if (hooks::injectRequested) {
            hooks::injectRequested = false;
            auto pids = ipc_client::FindAllRobloxPids();
            if (pids.empty()) discord_presence::SetState(discord_presence::State::WaitingRoblox);
            else {
                bool ok = ipc_client::InjectDll(pids[0], ipc_client::GetTrackerDllPath());
                discord_presence::SetState(ok ? discord_presence::State::Injected
                                              : discord_presence::State::InjectionFailed);
            }
        }
        if (!hooks::pendingScript.isEmpty()) {
            QString s = hooks::pendingScript; hooks::pendingScript.clear();
            auto pids = ipc_client::FindAllRobloxPids();
            if (!pids.empty() && ipc_client::SendScript(pids[0], s.toStdString()))
                discord_presence::SetState(discord_presence::State::Executing);
            else discord_presence::SetState(discord_presence::State::PipeNotReady);
        }
    });
    timer.start(50);

    int rc = app.exec();
    discord_presence::Shutdown();
    return rc;
}
