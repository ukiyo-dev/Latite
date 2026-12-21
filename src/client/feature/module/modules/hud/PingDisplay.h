#pragma once
#include "../../TextModule.h"
#include <atomic>

class PingDisplay : public TextModule {
public:
    PingDisplay();

    std::wstringstream text(bool isDefault, bool inEditor) override;

    void onDisable() override { ping.store(0); }

private:
    void onTick(Event& ev);
    void onLeaveGame(Event&) { ping.store(0); }

    std::atomic<int> ping { 0 };
};
