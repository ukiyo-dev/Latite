#include "pch.h"
#include "ScreenViewHooks.h"
#include "PacketHooks.h"
#include "client/feature/module/ModuleManager.h"
#include "client/feature/module/modules/hud/MovablePaperdoll.h"
#include "client/screen/ScreenManager.h"
#include "mc/common/client/gui/GuiData.h"
#include "mc/common/client/renderer/HudPlayerRenderer.h"
#include "client/event/Eventing.h"
#include "client/event/events/RenderLayerEvent.h"
#include "client/event/events/RenderGameEvent.h"
#include "mc/common/client/gui/controls/VisualTree.h"
#include "mc/common/client/gui/controls/UIControl.h"
#include "../Hooks.h"
#include <client/script/PluginManager.h>

namespace {
    std::shared_ptr<Hook> setupAndRenderHook;
    std::shared_ptr<Hook> hudPlayerRenderHook;
}

void __fastcall ScreenViewHooks::setupAndRender(SDK::ScreenView* view, void* ctx) {
    setupAndRenderHook->oFunc<decltype(&setupAndRender)>()(view, ctx);
    RenderLayerEvent ev { view, reinterpret_cast<SDK::MinecraftUIRenderContext*>(ctx) };
    Eventing::get().dispatch(ev);

    if (view->visualTree->rootControl->name == "debug_screen") {
        PluginManager::Event ev { L"render2d", {}, false };
        Latite::getPluginManager().dispatchEvent(ev);
    }

    static bool hasInitPacketSender = false;
    if (!hasInitPacketSender) {
        if (SDK::ClientInstance::get()->getLocalPlayer()) {
            Latite::getHooks().get<PacketHooks>().initPacketSender(
                SDK::ClientInstance::get()->getLocalPlayer()->packetSender);
            hasInitPacketSender = true;
        }
    }

    RenderGameEvent evt {};
    Eventing::get().dispatch(evt);
}

ScreenViewHooks::ScreenViewHooks()
    : HookGroup("ScreenView") {
    setupAndRenderHook =
        addHook(Signatures::ScreenView_setupAndRender.result, setupAndRender, "ScreenView::setupAndRender");
    if (Signatures::HudPlayerRenderer_render.result) {
        hudPlayerRenderHook =
            addHook(Signatures::HudPlayerRenderer_render.result, hudPlayerRenderer_render, "HudPlayerRenderer::render");
    } else {
        Logger::Warn("HudPlayerRenderer::render signature unresolved; paperdoll hook unavailable");
    }
}

void __fastcall ScreenViewHooks::hudPlayerRenderer_render(SDK::HudPlayerRenderer* renderer,
                                                          SDK::MinecraftUIRenderContext* renderCtx,
                                                          SDK::ClientInstance* client, SDK::UIControl* owner) {
    if (auto* paperdoll = Latite::getModuleManager().getMovablePaperdoll();
        paperdoll && paperdoll->isEnabled() && paperdoll->isActive()) {
        const bool inHudEditor = Latite::getScreenManager().get<HUDEditor>().isActive();
        if (paperdoll->isAlwaysShow() || inHudEditor) {
            return;
        }

        if (client) {
            if (auto* guiData = client->getGuiData();
                guiData && guiData->guiScale > 0.f && paperdoll->getScale() > 0.f) {
                SDK::UIControl controlStub = paperdoll->makeRenderControl(guiData->guiScale);
                hudPlayerRenderHook->oFunc<decltype(&hudPlayerRenderer_render)>()(renderer, renderCtx, client,
                                                                                  &controlStub);
                return;
            }
        }
    }

    hudPlayerRenderHook->oFunc<decltype(&hudPlayerRenderer_render)>()(renderer, renderCtx, client, owner);
}

bool ScreenViewHooks::renderHudPlayer(SDK::HudPlayerRenderer* renderer, SDK::MinecraftUIRenderContext* renderCtx,
                                      SDK::ClientInstance* client, SDK::UIControl* owner) {
    if (!hudPlayerRenderHook || !renderer || !renderCtx || !client || !owner) {
        return false;
    }

    hudPlayerRenderHook->oFunc<decltype(&hudPlayerRenderer_render)>()(renderer, renderCtx, client, owner);
    return true;
}
