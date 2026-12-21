#pragma once
#include "../../TextModule.h"
#include <chrono>
#include <mutex>

class JitterDisplay final : public TextModule {
public:
    JitterDisplay();
    void onDisable() override;
    std::wstringstream text(bool isDefault, bool inEditor) override;

private:
    void onReceive(Event&);
    void onLeave(Event&) { onDisable(); }
    using Clock = std::chrono::steady_clock;
    std::mutex mutex;
    Clock::time_point lastBatch {};
    double previousMs = 0.0;
    double jitterMs = 0.0;
};
