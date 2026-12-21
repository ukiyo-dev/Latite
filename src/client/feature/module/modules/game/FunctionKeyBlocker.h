#pragma once
#include "../../Module.h"

class FunctionKeyBlocker final : public Module {
public:
    FunctionKeyBlocker();

private:
    void onKey(Event& ev);
};
