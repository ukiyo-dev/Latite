#include "pch.h"
#include "MovablePaperdoll.h"
#include "client/Latite.h"
#include "client/event/Eventing.h"
#include "client/event/events/DrawHUDModulesEvent.h"
#include "client/event/events/RenderLayerEvent.h"
#include "client/feature/module/ModuleManager.h"
#include "client/memory/hook/hooks/ScreenViewHooks.h"
#include "client/screen/ScreenManager.h"
#include "client/screen/screens/HUDEditor.h"
#include <mc/common/client/game/ClientInstance.h>
#include <mc/common/client/game/MinecraftGame.h>
#include <mc/common/client/game/Options.h>
#include <mc/common/client/gui/GuiData.h>
#include <mc/common/client/gui/ScreenView.h>
#include <mc/common/client/gui/controls/VisualTree.h>
#include <mc/common/client/gui/controls/UIControl.h>
#include <mc/common/client/renderer/HudPlayerRenderer.h>

MovablePaperdoll::MovablePaperdoll()
    : HUDModule("Paperdoll", LocalizeString::get("client.hudmodule.movablePaperdoll.name"),
                LocalizeString::get("client.hudmodule.movablePaperdoll.desc"), HUD) {
    this->rect = { 0.f, 0.f, 30.f, 60.f };
    addSetting("alwaysShow", LocalizeString::get("client.hudmodule.movablePaperdoll.alwaysShow.name"),
               LocalizeString::get("client.hudmodule.movablePaperdoll.alwaysShow.desc"), alwaysShow);

    listen<RenderLayerEvent>(static_cast<EventListenerFunc>(&MovablePaperdoll::onRenderLayer), true,
                             10 /*need to overpower the hud renderer*/);
}

void MovablePaperdoll::render(DrawUtil&, bool, bool) {
}

SDK::UIControl MovablePaperdoll::makeRenderControl(float guiScale) const {
    SDK::UIControl control {};
    control.position = { rect.left / guiScale, rect.top / guiScale };
    control.flags = 0;
    const float extent = std::get<FloatValue>(scale).value * 15.f;
    control.bounds = { extent, extent };
    return control;
}

void MovablePaperdoll::onRenderLayer(Event& evG) {
    auto& ev = static_cast<RenderLayerEvent&>(evG);
    auto* client = SDK::ClientInstance::get();
    if (!client || !client->minecraftGame || !client->getLocalPlayer()) {
        return;
    }

    if (!this->isActive() || !this->isEnabled()) {
        return;
    }

    auto* view = ev.getScreenView();
    auto* renderCtx = ev.getUIRenderContext();
    auto* guiData = client->getGuiData();
    if (!view || !view->visualTree || !view->visualTree->rootControl || !renderCtx || !renderCtx->screenContext ||
        !guiData || guiData->guiScale <= 0.f) {
        return;
    }

    if (view->visualTree->rootControl->name != "hud_screen") {
        return;
    }

    const float guiScale = guiData->guiScale;
    this->rect.right = rect.left + 15.f * guiScale;
    this->rect.bottom = rect.top + 30.f * guiScale;

    const bool inHudEditor = Latite::getScreenManager().get<HUDEditor>().isActive();
    if (!isAlwaysShow() && !inHudEditor) {
        return;
    }

    if (getScale() <= 0.f) {
        return;
    }

    if (!inHudEditor) {
        if (!client->minecraftGame->isCursorGrabbed()) {
            return;
        }
        if (Latite::getModuleManager().shouldHideModulesForTabList()) {
            return;
        }
        if (auto* options = client->getOptions(); options && options->getHideHud()) {
            return;
        }
        DrawHUDModulesEvent drawEv {};
        if (Eventing::get().dispatch(drawEv)) {
            return;
        }
    }

    SDK::HudPlayerRenderer forcedRenderer {};
    forcedRenderer.timeToClose = 1.f;
    SDK::UIControl controlStub = makeRenderControl(guiScale);
    ScreenViewHooks::renderHudPlayer(&forcedRenderer, renderCtx, client, &controlStub);
}
