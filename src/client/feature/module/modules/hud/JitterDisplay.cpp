#include "pch.h"
#include "JitterDisplay.h"
#include "client/event/events/LeaveGameEvent.h"
#include "client/event/events/PacketReceiveEvent.h"
#include <cmath>

JitterDisplay::JitterDisplay()
    : TextModule("JitterDisplay", LocalizeString::get("client.textmodule.jitterDisplay.name"),
                 LocalizeString::get("client.textmodule.jitterDisplay.desc"), HUD) {
    suffix = TextValue(L" ms");
    listen<PacketReceiveEvent>(&JitterDisplay::onReceive);
    listen<LeaveGameEvent>(&JitterDisplay::onLeave);
}

void JitterDisplay::onDisable() {
    std::lock_guard lock(mutex);
    lastBatch = {};
    previousMs = jitterMs = 0.0;
}

void JitterDisplay::onReceive(Event&) {
    std::lock_guard lock(mutex);
    const auto now = Clock::now();
    const auto elapsed = now - lastBatch;
    // Packets dispatched together count as one sample. Do not carry jitter across pauses.
    if (lastBatch == Clock::time_point {} || elapsed > std::chrono::seconds(1)) {
        previousMs = jitterMs = 0.0;
    } else {
        if (elapsed < std::chrono::milliseconds(4)) return;
        const double ms = std::chrono::duration<double, std::milli>(elapsed).count();
        if (previousMs > 0) jitterMs += (std::abs(ms - previousMs) - jitterMs) / 16.0;
        previousMs = ms;
    }
    lastBatch = now;
}

std::wstringstream JitterDisplay::text(bool, bool inEditor) {
    std::wstringstream out;
    std::lock_guard lock(mutex);
    const bool stale = Clock::now() - lastBatch > std::chrono::seconds(1);
    out << (inEditor ? 3 : stale ? 0 : std::lround(jitterMs));
    return out;
}
