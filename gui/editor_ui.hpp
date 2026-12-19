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

// ... [tutto il codice di Bg, Lua, Title, tile, opt, EditorArea, Window identico a quello che hai mandato] ...
