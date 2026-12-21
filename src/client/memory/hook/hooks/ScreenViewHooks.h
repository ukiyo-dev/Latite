#pragma once
#include "../Hook.h"
#include "mc/common/client/gui/ScreenView.h"

namespace SDK {
    class HudPlayerRenderer;
    class MinecraftUIRenderContext;
    class ClientInstance;
    class UIControl;
}

class ScreenViewHooks : public HookGroup {
    static void __fastcall setupAndRender(SDK::ScreenView* view, void* ctx);
    static void __fastcall hudPlayerRenderer_render(SDK::HudPlayerRenderer* renderer,
                                                    SDK::MinecraftUIRenderContext* renderCtx,
                                                    SDK::ClientInstance* client, SDK::UIControl* owner);

public:
    ScreenViewHooks();
    static bool renderHudPlayer(SDK::HudPlayerRenderer* renderer, SDK::MinecraftUIRenderContext* renderCtx,
                                SDK::ClientInstance* client, SDK::UIControl* owner);
};
