#include "pch.h"
#include "FunctionKeyBlocker.h"
#include "client/event/events/KeyUpdateEvent.h"

FunctionKeyBlocker::FunctionKeyBlocker()
    : Module("FunctionKeyBlocker", LocalizeString::get("client.module.functionKeyBlocker.name"),
             LocalizeString::get("client.module.functionKeyBlocker.desc"), GAME) {
    listen<KeyUpdateEvent>(&FunctionKeyBlocker::onKey, false, 5);
}

void FunctionKeyBlocker::onKey(Event& ev) {
    auto& keyEvent = static_cast<KeyUpdateEvent&>(ev);
    const int code = keyEvent.getKey();
    auto* client = SDK::ClientInstance::get();
    if (client && client->minecraftGame && code >= VK_F1 && code <= VK_F12 && code != VK_F11 && code != getKeybind() &&
        code != Latite::get().getMenuKey() && !keyEvent.inUI()) {
        keyEvent.setCancelled();
    }
}
