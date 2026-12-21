#pragma once
#include "../../HUDModule.h"
#include <mc/common/client/gui/controls/UIControl.h>

class MovablePaperdoll : public HUDModule {
public:
    MovablePaperdoll();

    [[nodiscard]] virtual bool forceMinecraftRenderer() override { return true; }
    virtual void render(DrawUtil& ctx, bool isDefault, bool inEditor);

    void onRenderLayer(Event& ev);

    [[nodiscard]] bool isAlwaysShow() const { return std::get<BoolValue>(alwaysShow).value; }
    [[nodiscard]] SDK::UIControl makeRenderControl(float guiScale) const;

private:
    ValueType alwaysShow = BoolValue(false);
};
